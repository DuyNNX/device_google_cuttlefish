use android_hardware_nfc::aidl::android::hardware::nfc::{
    INfc, INfcClientCallback::INfcClientCallback, NfcCloseType::NfcCloseType, NfcConfig::NfcConfig,
    NfcEvent::NfcEvent, NfcStatus::NfcStatus, PresenceCheckAlgorithm::PresenceCheckAlgorithm,
    ProtocolDiscoveryConfig::ProtocolDiscoveryConfig,
};
use android_hardware_nfc::binder;
use async_trait::async_trait;
use binder::{Result, Strong};
use nix::sys::termios;
use std::os::fd::AsRawFd;
use tokio::fs::{File, OpenOptions};
use tokio::io::{AsyncReadExt, AsyncWriteExt};
use tokio::sync::Mutex;

enum State {
    Closed,
    Opened {
        client_callback: Strong<dyn INfcClientCallback>,
        #[allow(dead_code)]
        tasks: tokio::task::JoinSet<()>,
        writer: File,
    },
}

pub struct Nfc {
    dev_path: String,
    verbose_log: std::sync::atomic::AtomicBool,
    state: Mutex<State>,
}

impl Nfc {
    pub fn with_serial(dev_path: String) -> Self {
        Self {
            dev_path,
            state: Mutex::new(State::Closed),
            verbose_log: std::sync::atomic::AtomicBool::new(false),
        }
    }
}

fn makeraw(file: File) -> std::io::Result<File> {
    let fd = file.as_raw_fd();
    let mut attr = termios::tcgetattr(fd)?;

    termios::cfmakeraw(&mut attr);
    termios::tcsetattr(fd, termios::SetArg::TCSANOW, &attr)?;

    Ok(file)
}

impl binder::Interface for Nfc {}

#[async_trait]
impl INfc::INfcAsyncServer for Nfc {
    async fn open(&self, client_callback: &Strong<dyn INfcClientCallback>) -> Result<()> {
        log::debug!("open: {:?}", &self.dev_path);

        let serial = OpenOptions::new()
            .read(true)
            .write(true)
            .create(false)
            .open(&self.dev_path)
            .await
            .and_then(makeraw)
            .map_err(|_| binder::StatusCode::UNKNOWN_ERROR)?;

        let mut reader = serial.try_clone().await.map_err(|_| binder::StatusCode::UNKNOWN_ERROR)?;
        let writer = serial;

        let mut state = self.state.lock().await;
        if !matches!(*state, State::Closed) {
            return Err(binder::ExceptionCode::ILLEGAL_STATE.into());
        }

        let reader_client_callback = client_callback.clone();
        let mut tasks = tokio::task::JoinSet::new();

        tasks.spawn(async move {
            loop {
                const NCI_HEADER_SIZE: usize = 3;
                let mut buffer = vec![0; NCI_HEADER_SIZE];

                reader.read_exact(&mut buffer[0..NCI_HEADER_SIZE]).await.unwrap();

                let payload_length = buffer[2] as usize;
                buffer.resize(NCI_HEADER_SIZE + payload_length, 0);

                reader.read_exact(&mut buffer[NCI_HEADER_SIZE..]).await.unwrap();

                reader_client_callback.sendData(&buffer).unwrap();
            }
        });

        client_callback.sendEvent(NfcEvent::OPEN_CPLT, NfcStatus::OK)?;

        *state = State::Opened { client_callback: client_callback.clone(), tasks, writer };

        Ok(())
    }

    async fn close(&self, close_type: NfcCloseType) -> Result<()> {
        log::debug!("close: {:?}", close_type);

        let mut state = self.state.lock().await;

        if let State::Opened { ref client_callback, .. } = *state {
            client_callback.sendEvent(NfcEvent::CLOSE_CPLT, NfcStatus::OK)?;
            *state = State::Closed;
            Ok(())
        } else {
            Err(binder::ExceptionCode::ILLEGAL_STATE.into())
        }
    }

    async fn coreInitialized(&self) -> Result<()> {
        log::debug!("core_initialized");

        let state = self.state.lock().await;

        if let State::Opened { ref client_callback, .. } = *state {
            client_callback.sendEvent(NfcEvent::POST_INIT_CPLT, NfcStatus::OK)?;
            Ok(())
        } else {
            Err(binder::ExceptionCode::ILLEGAL_STATE.into())
        }
    }

    async fn factoryReset(&self) -> Result<()> {
        log::debug!("factory_reset");

        let state = self.state.lock().await;

        if let State::Closed = *state {
            // TODO send NCI_CORE_RESET command with reset type to reset all config.
            Ok(())
        } else {
            Err(binder::ExceptionCode::ILLEGAL_STATE.into())
        }
    }

    async fn getConfig(&self) -> Result<NfcConfig> {
        log::debug!("get_config");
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
            offHostESEPipeId: 0x00,
            offHostSIMPipeId: 0x00,
            defaultIsoDepRoute: 0x81_u8 as i8,
            hostAllowlist: vec![],
            presenceCheckAlgorithm: PresenceCheckAlgorithm::DEFAULT,
            nfaProprietaryCfg: ProtocolDiscoveryConfig {
                protocol18092Active: 0xff_u8 as i8,
                protocolBPrime: 0xff_u8 as i8,
                protocolDual: 0xff_u8 as i8,
                protocol15693: 0xff_u8 as i8,
                protocolKovio: 0xff_u8 as i8,
                protocolMifare: 0xff_u8 as i8,
                discoveryPollKovio: 0xff_u8 as i8,
                discoveryPollBPrime: 0xff_u8 as i8,
                discoveryListenBPrime: 0xff_u8 as i8,
            },
        })
    }

    async fn powerCycle(&self) -> Result<()> {
        log::debug!("power_cycle");

        let state = self.state.lock().await;

        if let State::Opened { ref client_callback, .. } = *state {
            client_callback.sendEvent(NfcEvent::OPEN_CPLT, NfcStatus::OK)?;
            Ok(())
        } else {
            Err(binder::ExceptionCode::ILLEGAL_STATE.into())
        }
    }

    async fn preDiscover(&self) -> Result<()> {
        log::debug!("pre_discover");

        let state = self.state.lock().await;

        if let State::Opened { ref client_callback, .. } = *state {
            client_callback.sendEvent(NfcEvent::PRE_DISCOVER_CPLT, NfcStatus::OK)?;
            Ok(())
        } else {
            Err(binder::ExceptionCode::ILLEGAL_STATE.into())
        }
    }

    async fn write(&self, data: &[u8]) -> Result<i32> {
        log::debug!("write");

        let mut state = self.state.lock().await;

        if let State::Opened { ref mut writer, .. } = *state {
            writer
                .write(data)
                .await
                .map(|written| written as i32)
                .map_err(|_| binder::ExceptionCode::TRANSACTION_FAILED.into())
        } else {
            Err(binder::ExceptionCode::ILLEGAL_STATE.into())
        }
    }

    async fn setEnableVerboseLogging(&self, enabled: bool) -> Result<()> {
        log::debug!("set_enable_verbose_logging: {}", enabled);
        self.verbose_log.store(enabled, std::sync::atomic::Ordering::SeqCst);
        Ok(())
    }

    async fn isVerboseLoggingEnabled(&self) -> Result<bool> {
        log::debug!("is_verbose_logging_enabled");
        Ok(self.verbose_log.load(std::sync::atomic::Ordering::SeqCst))
    }
}
