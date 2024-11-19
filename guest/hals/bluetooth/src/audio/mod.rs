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

mod a2dp;

pub struct BluetoothAudioProviderFactory {}

impl BluetoothAudioProviderFactory {
    pub fn new() -> Self {
        BluetoothAudioProviderFactory {}
    }
}

impl Interface for BluetoothAudioProviderFactory {}

impl IBluetoothAudioProviderFactory for BluetoothAudioProviderFactory {
    fn getProviderCapabilities(
        &self,
        session_type: SessionType,
    ) -> binder::Result<Vec<AudioCapabilities>> {
        info!("getProviderCapabilities({:?})", session_type);
        Ok(match session_type {
            SessionType::A2DP_SOFTWARE_ENCODING_DATAPATH => {
                // Describes the streaming capabilities of the Audio Server.
                // Note: the Bluetooth stack reads the information but never
                // explicitely uses it.
                vec![AudioCapabilities::PcmCapabilities(PcmCapabilities {
                    sampleRateHz: vec![8000, 16000, 32000, 44100, 48000, 88200, 96000],
                    channelMode: vec![ChannelMode::MONO, ChannelMode::STEREO],
                    bitsPerSample: vec![16, 24, 32],
                    dataIntervalUs: vec![],
                })]
            }
            SessionType::A2DP_HARDWARE_OFFLOAD_ENCODING_DATAPATH => {
                // Describes the offloading capabilities of the Bluetooth Audio HAL.
                // The HAL currently emulates SBC offloading only.
                vec![AudioCapabilities::A2dpCapabilities(CodecCapabilities {
                    codecType: CodecType::SBC,
                    capabilities: Capabilities::SbcCapabilities(SbcCapabilities {
                        sampleRateHz: vec![44100, 48000],
                        channelMode: vec![SbcChannelMode::MONO, SbcChannelMode::JOINT_STEREO],
                        blockLength: vec![4, 8, 12, 16],
                        numSubbands: vec![8],
                        allocMethod: vec![SbcAllocMethod::ALLOC_MD_L],
                        bitsPerSample: vec![16],
                        minBitpool: 2,
                        maxBitpool: 53,
                    }),
                })]
            }
            _ => {
                // Empty capabilities are returned when the session type is not
                // supported by the Bluetooth Audio HAL.
                vec![]
            }
        })
    }

    fn getProviderInfo(&self, session_type: SessionType) -> binder::Result<Option<ProviderInfo>> {
        info!("getProviderInfo({:?})", session_type);
        use CodecInfo::A2dp::A2dp;
        use CodecInfo::Transport::Transport;

        Ok(match session_type {
            SessionType::A2DP_HARDWARE_OFFLOAD_ENCODING_DATAPATH => {
                // Describes the offloading capabilities of the Bluetooth Audio HAL.
                // The HAL currently emulates SBC offloading only.
                Some(ProviderInfo {
                    name: "a2dp_encoding".to_owned(),
                    codecInfos: vec![CodecInfo::CodecInfo {
                        id: CodecId::CodecId::A2dp(CodecId::A2dp::A2dp::SBC),
                        name: "sbc".to_owned(),
                        // SBC codec specific information elements as defined by
                        // [A2DP - 4.3.2]. The capabilities must match the
                        // PCM characteristics exposed in the other fields.
                        transport: Transport::A2dp(A2dp {
                            capabilities: vec![0x3b, 0xf5, 0x02, 0x35],
                            channelMode: vec![ChannelMode::MONO, ChannelMode::STEREO],
                            samplingFrequencyHz: vec![44100, 48000],
                            bitdepth: vec![16],
                            lossless: false,
                        }),
                    }],
                    supportsMultidirectionalCapabilities: false,
                })
            }
            _ => None,
        })
    }

    fn openProvider(
        &self,
        session_type: SessionType,
    ) -> binder::Result<Strong<dyn IBluetoothAudioProvider>> {
        info!("openProvider({:?})", session_type);

        match session_type {
            SessionType::A2DP_SOFTWARE_ENCODING_DATAPATH
            | SessionType::A2DP_HARDWARE_OFFLOAD_ENCODING_DATAPATH => {
                Ok(BnBluetoothAudioProvider::new_binder(
                    a2dp::Encoder::new(session_type),
                    BinderFeatures::default(),
                ))
            }
            _ => Err(binder::ExceptionCode::ILLEGAL_ARGUMENT.into()),
        }
    }
}

#[allow(unused)]
struct BluetoothAudioProvider {
    #[allow(unused)]
    session_type: SessionType,
}

impl BluetoothAudioProvider {
    #[allow(unused)]
    fn new(session_type: SessionType) -> Self {
        BluetoothAudioProvider { session_type }
    }
}

impl binder::Interface for BluetoothAudioProvider {}

impl IBluetoothAudioProvider for BluetoothAudioProvider {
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
    fn updateAudioConfiguration(&self, _: &AudioConfiguration) -> binder::Result<()> {
        Err(binder::ExceptionCode::UNSUPPORTED_OPERATION.into())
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
        Err(binder::ExceptionCode::UNSUPPORTED_OPERATION.into())
    }
    fn getLeAudioBroadcastDatapathConfiguration(
        &self,
        _: &AudioContext,
        _: &[BroadcastStreamMap],
    ) -> binder::Result<LeAudioDataPathConfiguration> {
        Err(binder::ExceptionCode::UNSUPPORTED_OPERATION.into())
    }
}

impl IModule for BluetoothAudioProviderFactory {
    fn resetAudioPatch(&self, _: i32) -> binder::Result<()> {
        todo!()
    }
    fn resetAudioPortConfig(&self, _: i32) -> binder::Result<()> {
        todo!()
    }
    fn getMasterMute(&self) -> binder::Result<bool> {
        Ok(false)
    }
    fn setMasterMute(&self, _: bool) -> binder::Result<()> {
        Err(binder::ExceptionCode::UNSUPPORTED_OPERATION.into())
    }
    fn getMasterVolume(&self) -> binder::Result<f32> {
        Err(binder::ExceptionCode::UNSUPPORTED_OPERATION.into())
    }
    fn setMasterVolume(&self, _: f32) -> binder::Result<()> {
        Err(binder::ExceptionCode::UNSUPPORTED_OPERATION.into())
    }
    fn getMicMute(&self) -> binder::Result<bool> {
        Err(binder::ExceptionCode::UNSUPPORTED_OPERATION.into())
    }
    fn setMicMute(&self, _: bool) -> binder::Result<()> {
        Err(binder::ExceptionCode::UNSUPPORTED_OPERATION.into())
    }
    fn getMicrophones(&self) -> binder::Result<Vec<MicrophoneInfo>> {
        Ok(vec![])
    }
    fn updateAudioMode(&self, _: AudioMode) -> binder::Result<()> {
        Ok(())
    }
    fn updateScreenRotation(&self, _: ScreenRotation) -> binder::Result<()> {
        Ok(())
    }
    fn updateScreenState(&self, _: bool) -> binder::Result<()> {
        Ok(())
    }
    fn getSoundDose(&self) -> binder::Result<Option<binder::Strong<dyn ISoundDose + 'static>>> {
        todo!()
    }
    fn generateHwAvSyncId(&self) -> binder::Result<i32> {
        Err(binder::ExceptionCode::UNSUPPORTED_OPERATION.into())
    }
    fn getVendorParameters(
        &self,
        _: &[std::string::String],
    ) -> binder::Result<Vec<VendorParameter>> {
        Err(binder::ExceptionCode::ILLEGAL_ARGUMENT.into())
    }
    fn setVendorParameters(&self, _: &[VendorParameter], _: bool) -> binder::Result<()> {
        Err(binder::ExceptionCode::ILLEGAL_ARGUMENT.into())
    }
    fn addDeviceEffect(&self, _: i32, _: &Strong<dyn IEffect + 'static>) -> binder::Result<()> {
        Err(binder::ExceptionCode::UNSUPPORTED_OPERATION.into())
    }
    fn removeDeviceEffect(&self, _: i32, _: &Strong<dyn IEffect + 'static>) -> binder::Result<()> {
        Err(binder::ExceptionCode::UNSUPPORTED_OPERATION.into())
    }
    fn getMmapPolicyInfos(
        &self,
        _: AudioMMapPolicyType,
    ) -> binder::Result<Vec<AudioMMapPolicyInfo>> {
        todo!()
    }
    fn supportsVariableLatency(&self) -> binder::Result<bool> {
        Ok(false)
    }
    fn getAAudioMixerBurstCount(&self) -> binder::Result<i32> {
        Err(binder::ExceptionCode::UNSUPPORTED_OPERATION.into())
    }
    fn getAAudioHardwareBurstMinUsec(&self) -> binder::Result<i32> {
        Err(binder::ExceptionCode::UNSUPPORTED_OPERATION.into())
    }
    fn setModuleDebug(&self, _: &ModuleDebug) -> binder::Result<()> {
        Ok(())
    }
    fn getTelephony(&self) -> binder::Result<Option<Strong<dyn ITelephony + 'static>>> {
        Ok(None)
    }
    fn getBluetooth(&self) -> binder::Result<Option<Strong<dyn IBluetooth + 'static>>> {
        todo!()
    }
    fn getBluetoothA2dp(&self) -> binder::Result<Option<Strong<dyn IBluetoothA2dp + 'static>>> {
        todo!()
    }
    fn getBluetoothLe(&self) -> binder::Result<Option<Strong<dyn IBluetoothLe + 'static>>> {
        todo!()
    }
    fn connectExternalDevice(&self, _: &AudioPort) -> binder::Result<AudioPort> {
        todo!()
    }
    fn disconnectExternalDevice(&self, _: i32) -> binder::Result<()> {
        todo!()
    }
    fn getAudioPatches(&self) -> binder::Result<Vec<AudioPatch>> {
        todo!()
    }
    fn getAudioPort(&self, _: i32) -> binder::Result<AudioPort> {
        todo!()
    }
    fn getAudioPortConfigs(&self) -> binder::Result<Vec<AudioPortConfig>> {
        todo!()
    }
    fn getAudioPorts(&self) -> binder::Result<Vec<AudioPort>> {
        todo!()
    }
    fn getAudioRoutes(&self) -> binder::Result<Vec<AudioRoute>> {
        todo!()
    }
    fn getAudioRoutesForAudioPort(&self, _: i32) -> binder::Result<Vec<AudioRoute>> {
        todo!()
    }
    fn openInputStream(
        &self,
        _: &OpenInputStreamArguments,
    ) -> binder::Result<OpenInputStreamReturn> {
        todo!()
    }
    fn openOutputStream(
        &self,
        _: &OpenOutputStreamArguments,
    ) -> binder::Result<OpenOutputStreamReturn> {
        todo!()
    }
    fn getSupportedPlaybackRateFactors(&self) -> binder::Result<SupportedPlaybackRateFactors> {
        Err(binder::ExceptionCode::UNSUPPORTED_OPERATION.into())
    }
    fn setAudioPatch(&self, _: &AudioPatch) -> binder::Result<AudioPatch> {
        todo!()
    }
    fn setAudioPortConfig(
        &self,
        _: &AudioPortConfig,
        _: &mut AudioPortConfig,
    ) -> binder::Result<bool> {
        todo!()
    }
    fn prepareToDisconnectExternalDevice(&self, _: i32) -> binder::Result<()> {
        todo!()
    }
}
