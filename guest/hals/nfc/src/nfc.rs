// Copyright 2023, The Android Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

//! NFC Service implementation with NFC AIDL HAL (`INfc.aidl`)
//!
//! `INfc.aidl` only has blocking calls, but calls are called by multiple thread
//! so implementation should prepare calls from multiple thread.

use android_hardware_nfc::aidl::android::hardware::nfc::{
    INfc::INfcAsyncServer, INfcClientCallback::INfcClientCallback, NfcCloseType::NfcCloseType,
    NfcConfig::NfcConfig, NfcEvent::NfcEvent, NfcStatus::NfcStatus,
};
use async_trait::async_trait;
use binder::{DeathRecipient, IBinder, Interface, Result, Strong};
use log::{error, info};

use tokio::io::unix::AsyncFd;
use tokio::select;
use tokio::sync::Mutex;
use tokio_util::sync::CancellationToken;

use std::fs::{File, OpenOptions};
use std::io::{self, Read, Write};
use std::os::fd::AsRawFd;
use std::path::{Path, PathBuf};
use std::sync::Arc;

const NCI_HEADER_SIZE: usize = 3;

struct NfcClient {
    device: File,
    callback: Strong<dyn INfcClientCallback>,
    death_recipient: DeathRecipient,
    cancellation_token: CancellationToken,
    task_handle: tokio::task::JoinHandle<()>,
}

impl NfcClient {
    fn send_data_callback(&self, data: &[u8]) -> binder::Result<()> {
        match self.callback.sendData(data) {
            Err(err) => {
                info!("Failed to send data: {err}");
                Err(err)
            }
            _ => Ok(()),
        }
    }

    fn send_event_callback(&self, event: NfcEvent, status: NfcStatus) -> binder::Result<()> {
        match self.callback.sendEvent(event, status) {
            Err(err) => {
                info!("Failed to send event: {err}");
                Err(err)
            }
            _ => Ok(()),
        }
    }
}

#[derive(Default)]
enum NfcServiceStatus {
    #[default]
    Closed,
    Opened(NfcClient),
}

impl NfcServiceStatus {
    fn unwrap_mut_opened(&mut self) -> &mut NfcClient {
        match self {
            NfcServiceStatus::Opened(client) => client,
            _ => unreachable!(),
        }
    }

    fn ensure_opened(&self) -> binder::Result<&NfcClient> {
        match self {
            NfcServiceStatus::Opened(client) => Ok(client),
            _ => {
                error!("NFC isn't opened");
                Err(binder::Status::new_service_specific_error(NfcStatus::FAILED.0, None))
            }
        }
    }

    fn ensure_opened_mut(&mut self) -> binder::Result<&mut NfcClient> {
        match self {
            NfcServiceStatus::Opened(client) => Ok(client),
            _ => {
                error!("NFC isn't opened");
                Err(binder::Status::new_service_specific_error(NfcStatus::FAILED.0, None))
            }
        }
    }

    /// Terminate the reader task.
    async fn close(&mut self) -> binder::Result<()> {
        match self {
            NfcServiceStatus::Opened(client) => {
                client.callback.as_binder().unlink_to_death(&mut client.death_recipient)?;
                client.send_event_callback(NfcEvent::CLOSE_CPLT, NfcStatus::OK)?;
                client.cancellation_token.cancel();
                client.task_handle.join().await;
                *self = NfcServiceStatus::Closed;
                Ok(())
            }
            _ => Err(binder::Status::new_service_specific_error(NfcStatus::FAILED.0, None)),
        }
    }
}

#[derive(Default)]
struct NfcHalConfig {
    dbg_logging: bool,
}

#[derive(Default)]
pub struct NfcService {
    dev_path: PathBuf,
    status: Arc<Mutex<NfcServiceStatus>>,
    config: Arc<Mutex<NfcHalConfig>>,
}

impl NfcService {
    pub fn new(dev_path: &Path) -> NfcService {
        NfcService { dev_path: dev_path.to_path_buf(), ..Default::default() }
    }
}

impl Interface for NfcService {}

fn set_console_fd_raw(file: &mut File) -> io::Result<()> {
    let fd = file.as_raw_fd();

    // Configure the file descritpro as raw fd.
    use nix::sys::termios::*;
    let mut attrs = tcgetattr(fd)?;
    cfmakeraw(&mut attrs);
    tcsetattr(fd, SetArg::TCSANOW, &attrs)?;

    // Configure the file descriptor as non blocking.
    use nix::fcntl::*;
    let flags = OFlag::from_bits(fcntl(fd, FcntlArg::F_GETFL)?).unwrap();
    fcntl(fd, FcntlArg::F_SETFL(flags | OFlag::O_NONBLOCK))?;
}


/// Wrapper around Read::read to handle EWOULDBLOCK.
/// /!\ will actively wait for more data, make sure to call
/// this method only when data is immediately expected.
fn read_exact(file: &mut File, mut buf: &mut [u8]) -> io::Result<()> {
    while buf.len() > 0 {
        match file.read(buf) {
            Ok(0) => panic!("unexpectedly reached end of file"),
            Ok(read_len) => buf = &mut buf[read_len..],
            Err(err) if err.kind() == io::ErrorKind::WouldBlock => continue,
            Err(err) => return Err(err),
        }
    }
    Ok(())
}

#[async_trait]
impl INfcAsyncServer for NfcService {
    async fn open(&self, callback: &Strong<dyn INfcClientCallback>) -> binder::Result<()> {
        info!("open");

        let mut status = self.status.lock().await;
        if let NfcServiceStatus::Opened(_) = *status {
            status.close().await?;
        }

        let status_death_recipient = self.status.clone();

        let mut death_recipient = DeathRecipient::new(move || {
            let mut status = status_death_recipient.blocking_lock();
            if let NfcServiceStatus::Opened(ref mut client) = *status {
                info!("Nfc service has died");
                // Just set status to closed, because no need to unlink
                // DeathRecipient nor send event callback.
                client.cancellation_token.cancel();
                *status = NfcServiceStatus::Closed;
            }
        });

        callback.as_binder().link_to_death(&mut death_recipient)?;

        // Must share FD for reading and writing.
        let mut device = OpenOptions::new()
            .read(true)
            .write(true)
            .create(false)
            .open(self.dev_path.as_path())
            .await
            .expect("Failed to open virtio-console device");

        // Make FD raw mode for sending raw bytes via console
        // driver (virtio-console),
        set_console_fd_raw(&mut device)
            .expect("Failed to configure virtio-console fd");

        let cancellation_token = CancellationToken::new();
        let cloned_callback = callback.clone();
        let cloned_cancellation_token = token.clone();
        let cloned_device = device
            .try_clone()
            .expect("Failed to clone virtio-console device for reading");

        let task_handle = tokio::task::spawn(async move {
            info!("NCI reader task started");
            let mut reader = AsyncFd::new(cloned_device).unwrap();

            loop {
                let mut buffer = vec![0; NCI_HEADER_SIZE];

                // The only time where the task can be safely
                // cancelled is when no packet bytes have been read.
                //
                // - read_exact() cannot be used here since it is not
                //   cancellation safe.
                // - read() cannot be used because it cannot be cancelled:
                //   the syscall is executed blocking on the threadpool
                //   and completes after termination of the task when
                //   the pipe receives more data.
                let read_len = loop {
                    // On some platforms, the readiness detecting mechanism
                    // relies on edge-triggered notifications. This means that
                    // the OS will only notify Tokio when the file descriptor
                    // transitions from not-ready to ready. For this to work
                    // you should first try to read or write and only poll for
                    // readiness if that fails with an error of 
                    // std::io::ErrorKind::WouldBlock.
                    match reader.get_mut().read(&mut buffer) {
                        Ok(0) => {
                            log::error!("file unexpectedly closed");
                            return;
                        }
                        Ok(read_len) => break read_len,
                        Err(err) if err.kind() == io::ErrorKind::WouldBlock => (),
                        Err(_) => panic!("unexpected read failure"),
                    }

                    let mut guard = select! {
                        _ = cloned_cancellation_token.cancelled() => {
                            info!("task is cancelled!");
                            return;
                        },
                        result = reader.readable() => result.unwrap()
                    };

                    guard.clear_ready();
                };

                // Read the remaining header bytes, if truncated.
                read_exact(reader.get_mut(), &mut buffer[read_len..]).unwrap();

                let length = buffer[2] as usize + NCI_HEADER_SIZE;
                buffer.resize(length, 0);

                // Read the payload bytes.
                read_exact(reader.get_mut(), &mut buffer[NCI_HEADER_SIZE..]).unwrap();

                cloned_callback.sendData(&buffer).unwrap();
            }
        });

        *status = NfcServiceStatus::Opened(NfcClient {
            device,
            callback,
            death_recipient,
            cancellation_token,
            task_handle,
        });

        status
            .unwrap_mut_opened()
            .send_event_callback(NfcEvent::OPEN_CPLT, NfcStatus::OK)
    }

    async fn close(&self, _close_type: NfcCloseType) -> binder::Result<()> {
        info!("close");

        let mut status = self.status.lock().await;
        match *status {
            NfcServiceStatus::Opened(_) => status.close().await,
            _ => {
                error!("NFC isn't opened");
                Err(binder::Status::new_service_specific_error(NfcStatus::FAILED.0, None))
            }
        }
    }

    async fn coreInitialized(&self) -> binder::Result<()> {
        info!("coreInitialized");
        let status = self.status.lock().await;
        let client = status.ensure_opened()?;
        client.send_event_callback(NfcEvent::POST_INIT_CPLT, NfcStatus::OK)
    }

    async fn factoryReset(&self) -> binder::Result<()> {
        info!("factoryReset");
        let _status = self.status.lock().await;
        // No-op
        Ok(())
    }

    async fn getConfig(&self) -> binder::Result<NfcConfig> {
        info!("getConfig");
        let _status = self.status.lock().await;
        // TODO: read config from libnfc-hal-cf.conf (/apex/<name>/etc)
        Ok(NfcConfig {
            nfaPollBailOutMode: true,
            maxIsoDepTransceiveLength: 0xFEFF,
            defaultOffHostRoute: 0x81_u8 as i8,
            defaultOffHostRouteFelica: 0x81_u8 as i8,
            defaultSystemCodeRoute: 0x00,
            defaultSystemCodePowerState: 0x3B,
            defaultRoute: 0x00,
            offHostRouteUicc: vec![0x81],
            offHostRouteEse: vec![0x81],
            defaultIsoDepRoute: 0x81_u8 as i8,
            ..Default::default()
        })
    }

    async fn powerCycle(&self) -> binder::Result<()> {
        info!("powerCycle");
        let status = self.status.lock().await;
        let client = status.ensure_opened()?;
        client.send_event_callback(NfcEvent::OPEN_CPLT, NfcStatus::OK)
    }

    async fn preDiscover(&self) -> binder::Result<()> {
        info!("preDiscover");
        let status = self.status.lock().await;
        let client = status.ensure_opened()?;
        client.send_event_callback(NfcEvent::PRE_DISCOVER_CPLT, NfcStatus::OK)
    }

    async fn write(&self, data: &[u8]) -> binder::Result<i32> {
        info!("write");
        let mut status = self.status.lock().await;
        let client = status.ensure_opened_mut()?;
        client.device.write(data).expect("Failed to write virtio-console device");

        Ok(data.len().try_into().unwrap())
    }

    async fn setEnableVerboseLogging(&self, enable: bool) -> binder::Result<()> {
        info!("setEnableVerboseLogging");
        let mut config = self.config.lock().await;
        config.dbg_logging = enable;
        Ok(())
    }

    async fn isVerboseLoggingEnabled(&self) -> binder::Result<bool> {
        info!("isVerboseLoggingEnabled");
        let config = self.config.lock().await;
        Ok(config.dbg_logging)
    }
}
