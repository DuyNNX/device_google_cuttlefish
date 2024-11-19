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

//! Bluetooth Audio Service implementation.

#![allow(unused_imports)]

use android_hardware_common_fmq::aidl::android::hardware::common::fmq::{
    MQDescriptor::MQDescriptor,
    SynchronizedReadWrite::SynchronizedReadWrite,
};
use android_hardware_bluetooth_audio::aidl::android::hardware::bluetooth::audio::{
    A2dpConfiguration::A2dpConfiguration,
    A2dpConfigurationHint::A2dpConfigurationHint,
    A2dpRemoteCapabilities::A2dpRemoteCapabilities,
    A2dpStatus::A2dpStatus,
    AudioCapabilities::AudioCapabilities,
    AudioConfiguration::AudioConfiguration,
    BluetoothAudioStatus::BluetoothAudioStatus,
    ChannelMode::ChannelMode,
    CodecCapabilities::{Capabilities::Capabilities, CodecCapabilities},
    CodecId, CodecInfo,
    CodecParameters::CodecParameters,
    CodecType::CodecType,
    IBluetoothAudioPort::IBluetoothAudioPort,
    IBluetoothAudioProvider::{
        BnBluetoothAudioProvider,
        IBluetoothAudioProvider,
        StreamConfig::StreamConfig,
        AseState::AseState,
        LeAudioDeviceCapabilities::LeAudioDeviceCapabilities,
        LeAudioBroadcastConfigurationRequirement::LeAudioBroadcastConfigurationRequirement,
        LeAudioBroadcastConfigurationSetting::LeAudioBroadcastConfigurationSetting,
        LeAudioDataPathConfiguration::LeAudioDataPathConfiguration,
        LeAudioDataPathConfigurationPair::LeAudioDataPathConfigurationPair,
        LeAudioAseConfigurationSetting::LeAudioAseConfigurationSetting,
        LeAudioAseQosConfigurationRequirement::LeAudioAseQosConfigurationRequirement,
        LeAudioAseQosConfigurationPair::LeAudioAseQosConfigurationPair,
        LeAudioConfigurationRequirement::LeAudioConfigurationRequirement,
    },
    IBluetoothAudioProviderFactory::{IBluetoothAudioProviderFactory, ProviderInfo::ProviderInfo},
    LeAudioBroadcastConfiguration::BroadcastStreamMap::BroadcastStreamMap,
    LatencyMode::LatencyMode,
    PcmCapabilities::PcmCapabilities,
    SbcAllocMethod::SbcAllocMethod,
    SbcCapabilities::SbcCapabilities,
    SbcChannelMode::SbcChannelMode,
    SessionType::SessionType,
};
use android_hardware_bluetooth_audio::aidl::android::hardware::bluetooth::audio::{
    MetadataLtv::MetadataLtv,
    AudioContext::AudioContext,
};
use android_hardware_audio_core::aidl::android::hardware::audio::core::{
    IModule::{
        IModule,
        ScreenRotation::ScreenRotation,
        SupportedPlaybackRateFactors::SupportedPlaybackRateFactors,
        OpenOutputStreamArguments::OpenOutputStreamArguments,
        OpenOutputStreamReturn::OpenOutputStreamReturn,
        OpenInputStreamArguments::OpenInputStreamArguments,
        OpenInputStreamReturn::OpenInputStreamReturn,
    },
    ITelephony::ITelephony,
    IBluetoothA2dp::IBluetoothA2dp,
    IBluetooth::IBluetooth,
    IBluetoothLe::IBluetoothLe,
    VendorParameter::VendorParameter,
    AudioPatch::AudioPatch,
    AudioRoute::AudioRoute,
    ModuleDebug::ModuleDebug,
};
use android_media_audio_common_types::aidl::android::media::audio::common::{
    MicrophoneInfo::MicrophoneInfo,
    AudioMMapPolicyInfo::AudioMMapPolicyInfo,
    AudioMMapPolicyType::AudioMMapPolicyType,
    AudioMode::AudioMode,
    AudioPort::AudioPort,
    AudioPortConfig::AudioPortConfig,
};
use android_hardware_audio_core_sounddose::aidl::android::hardware::audio::core::sounddose::ISoundDose::ISoundDose;
use android_hardware_audio_effect::aidl::android::hardware::audio::effect::IEffect::IEffect;

use async_trait::async_trait;
use binder::{BinderFeatures, DeathRecipient, IBinder, Interface, Strong};
use log::{debug, error, info};
use std::sync::Arc;

/// Audio provider for the A2DP hardware offload encoding datapath.
pub struct Encoder {
    #[allow(unused)]
    session_type: SessionType,
}

impl Encoder {
    pub fn new(session_type: SessionType) -> Self {
        Encoder { session_type }
    }
}

impl binder::Interface for Encoder {}

impl IBluetoothAudioProvider for Encoder {
    fn endSession(&self) -> binder::Result<()> {
        todo!()
    }

    fn startSession(
        &self,
        _: &Strong<dyn IBluetoothAudioPort + 'static>,
        _: &AudioConfiguration,
        _: &[LatencyMode],
    ) -> binder::Result<MQDescriptor<i8, SynchronizedReadWrite>> {
        todo!()
    }

    fn streamStarted(&self, _: BluetoothAudioStatus) -> binder::Result<()> {
        todo!()
    }

    fn streamSuspended(&self, _: BluetoothAudioStatus) -> binder::Result<()> {
        todo!()
    }

    fn setLowLatencyModeAllowed(&self, _: bool) -> binder::Result<()> {
        todo!()
    }

    fn parseA2dpConfiguration(
        &self,
        _: &CodecId::CodecId,
        _: &[u8],
        _: &mut CodecParameters,
    ) -> binder::Result<A2dpStatus> {
        todo!()
    }

    fn getA2dpConfiguration(
        &self,
        _: &[A2dpRemoteCapabilities],
        _: &A2dpConfigurationHint,
    ) -> binder::Result<Option<A2dpConfiguration>> {
        todo!()
    }

    fn updateAudioConfiguration(&self, _: &AudioConfiguration) -> binder::Result<()> {
        Err(binder::ExceptionCode::UNSUPPORTED_OPERATION.into())
    }

    fn setCodecPriority(&self, _: &CodecId::CodecId, _: i32) -> binder::Result<()> {
        Err(binder::ExceptionCode::UNSUPPORTED_OPERATION.into())
    }

    fn getLeAudioAseConfiguration(
        &self,
        _: Option<&[Option<LeAudioDeviceCapabilities>]>,
        _: Option<&[Option<LeAudioDeviceCapabilities>]>,
        _: &[LeAudioConfigurationRequirement],
    ) -> binder::Result<Vec<LeAudioAseConfigurationSetting>> {
        Err(binder::ExceptionCode::UNSUPPORTED_OPERATION.into())
    }

    fn getLeAudioAseQosConfiguration(
        &self,
        _: &LeAudioAseQosConfigurationRequirement,
    ) -> binder::Result<LeAudioAseQosConfigurationPair> {
        Err(binder::ExceptionCode::UNSUPPORTED_OPERATION.into())
    }

    fn getLeAudioAseDatapathConfiguration(
        &self,
        _: Option<&StreamConfig>,
        _: Option<&StreamConfig>,
    ) -> binder::Result<LeAudioDataPathConfigurationPair> {
        Err(binder::ExceptionCode::UNSUPPORTED_OPERATION.into())
    }

    fn onSinkAseMetadataChanged(
        &self,
        _: AseState,
        _: i32,
        _: i32,
        _: Option<&[Option<MetadataLtv>]>,
    ) -> binder::Result<()> {
        Err(binder::ExceptionCode::UNSUPPORTED_OPERATION.into())
    }

    fn onSourceAseMetadataChanged(
        &self,
        _: AseState,
        _: i32,
        _: i32,
        _: Option<&[Option<MetadataLtv>]>,
    ) -> binder::Result<()> {
        Err(binder::ExceptionCode::UNSUPPORTED_OPERATION.into())
    }

    fn getLeAudioBroadcastConfiguration(
        &self,
        _: Option<&[Option<LeAudioDeviceCapabilities>]>,
        _: &LeAudioBroadcastConfigurationRequirement,
    ) -> binder::Result<LeAudioBroadcastConfigurationSetting> {
        todo!()
    }

    fn getLeAudioBroadcastDatapathConfiguration(
        &self,
        _: &AudioContext,
        _: &[BroadcastStreamMap],
    ) -> binder::Result<LeAudioDataPathConfiguration> {
        Err(binder::ExceptionCode::UNSUPPORTED_OPERATION.into())
    }
}
