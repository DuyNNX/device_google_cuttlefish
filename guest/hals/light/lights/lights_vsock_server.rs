/*
 * Copyright (C) 2023 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
//! This module provides a Vsock Server helper.

use log::info;
use serde::Serialize;
use serde_json::json;
use std::sync::atomic::{AtomicBool, Ordering};
use std::sync::{Arc, Mutex};
use std::{thread, time};
use vsock_utils::VsockServerConnection;

/// Serializable Light information.
#[derive(Serialize)]
pub struct SerializableLight {
    id: u32,
    color: u32,
    light_type: u8,
    // Should be expanded as needed by improvements to the client.
}

impl SerializableLight {
    pub fn new(id: u32, color: u32, light_type: u8) -> Self {
        Self { id, color, light_type }
    }
}

/// Vsock server helper.
pub struct VsockServer {
    vsock_connection: Arc<Mutex<VsockServerConnection>>,
    is_server_running: Arc<AtomicBool>,
    thread_handle: Option<thread::JoinHandle<()>>,
}

impl VsockServer {
    pub fn new() -> Self {
        Self {
            vsock_connection: Arc::new(Mutex::new(VsockServerConnection::new())),
            is_server_running: Arc::new(AtomicBool::new(false)),
            thread_handle: None,
        }
    }

    /// Spawns a thread to start accepting connections from clients.
    pub fn start(&mut self, port: u32, cid: u32) {
        self.stop();
        info!("Starting vsocks server for Lights service on port {} cid {}", port, cid);

        self.is_server_running.store(true, Ordering::SeqCst);

        let vsock_connection = self.vsock_connection.clone();
        let is_running = self.is_server_running.clone();
        self.thread_handle = Some(thread::spawn(move || {
            while is_running.load(Ordering::SeqCst) {
                let mut connection = vsock_connection.lock().unwrap();
                if !connection.is_connected() && connection.connect(port, cid) {
                    info!("Lights service Vsock server connection established.");

                    let start_message = json!({
                        "event": "VIRTUAL_DEVICE_START_LIGHTS_SESSION",
                    });

                    connection.write_message(&serde_json::to_string(&start_message).unwrap());
                } else if connection.is_connected() {
                    // If we connected, drop the lock and sleep for some seconds.
                    drop(connection);
                    thread::sleep(time::Duration::from_secs(10));
                }
            }
        }));
    }

    /// Stops the server thread.
    pub fn stop(&mut self) {
        info!("Stopping vsocks server for Lights service");

        self.is_server_running.store(false, Ordering::SeqCst);

        let mut connection = self.vsock_connection.lock().unwrap();
        if connection.is_connected() {
            let stop_message = json!({
                "event": "VIRTUAL_DEVICE_STOP_LIGHTS_SESSION",
            });

            connection.write_message(&serde_json::to_string(&stop_message).unwrap());
        }

        connection.server_shutdown();

        if self.thread_handle.is_some() {
            let handle = self.thread_handle.take().expect("Thread handle should be valid");
            if handle.is_finished() {
                handle.join().expect("Could not join thread");
            }
        }
    }

    pub fn send_lights_state(&self, lights: Vec<SerializableLight>) {
        let mut connection = self.vsock_connection.lock().unwrap();
        if !connection.is_connected() {
            info!("Lights service failed sending lights state to client. No connection.");
            return;
        }

        let json = json!({
            "event": "VIRTUAL_DEVICE_LIGHTS_UPDATE",
            "lights": lights,
        });

        connection.write_message(&serde_json::to_string(&json).unwrap());
    }
}

impl Default for VsockServer {
    fn default() -> Self {
        Self::new()
    }
}

impl Drop for VsockServer {
    fn drop(&mut self) {
        self.stop();
    }
}
