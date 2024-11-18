// Copyright 2024, The Android Open Source Project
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

//! Cuttlefish combined Bluetooth services
//!  - android.hardware.bluetooth.IBluetoothHci/default
//!  - android.hardware.bluetooth.audio.IBluetoothAudioProviderFactory/default
//!  - android.hardware.audio.core.IModule/default

#![allow(unused_imports)]

use android_hardware_bluetooth::aidl::android::hardware::bluetooth::{
    IBluetoothHci::BnBluetoothHci,
};
use android_hardware_bluetooth_audio::aidl::android::hardware::bluetooth::audio::{
    IBluetoothAudioProviderFactory::BnBluetoothAudioProviderFactory,
};
use binder::{self, BinderFeatures, ProcessState};
use log::{error, info};

mod audio;
mod hci;
// mod finder;

fn main() {
    android_logger::init_once(
        android_logger::Config::default()
            .with_tag("bluetooth-cf")
            .with_max_level(log::LevelFilter::Debug),
    );

    // Redirect panic messages to logcat.
    std::panic::set_hook(Box::new(|message| {
        error!("{}", message);
        std::process::exit(0);
    }));

    // Start binder thread pool with the minimum threads pool (= 1),
    // because Bluetooth APEX is the only user of the Bluetooth Audio HAL.
    ProcessState::set_thread_pool_max_thread_count(0);
    ProcessState::start_thread_pool();

    // Prepare Tokio runtime with default (multi-threaded) configurations.
    // We'll spawn I/O threads in AIDL calls, so Runtime can't create with current thread
    // as other HALs do.
    //let runtime = Runtime::new().expect("Failed to initialize Tokio runtime");

    let hci_binder =
        BnBluetoothHci::new_binder(hci::BluetoothHci::new("/dev/hvc5"), BinderFeatures::default());

    info!("Starting ..IBluetoothHci/default");
    binder::add_service("android.hardware.bluetooth.IBluetoothHci/default", hci_binder.as_binder())
        .expect("Failed to register IBluetoothHci/default service");

    let audio_binder = BnBluetoothAudioProviderFactory::new_binder(
        audio::BluetoothAudioProviderFactory::new(),
        BinderFeatures::default(),
    );

    info!("Starting ..IBluetoothAudioProviderFactory/default");
    binder::add_service(
        "android.hardware.bluetooth.audio.IBluetoothAudioProviderFactory/default",
        audio_binder.as_binder(),
    )
    .expect("Failed to register IBluetoothAudioProviderFactory/default service");
    info!("Starting ..IModule/bluetooth");
    binder::add_service("android.hardware.audio.core.IModule/bluetooth", audio_binder.as_binder())
        .expect("Failed to register IModule/bluetooth service");

    ProcessState::join_thread_pool();
    info!("The Bluetooth HAL is shutting down");
}
