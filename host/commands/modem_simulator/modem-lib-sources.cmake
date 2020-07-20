# Copyright (C) 2020 The Android Open Source Project
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#      http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

# the purpose of this file is to help build a standalone
# library to link into android emulator

set(modem_simulator_lib_sources
    ${MODEM_SIMULATOR_ROOT}/call_service.cpp
    ${MODEM_SIMULATOR_ROOT}/channel_monitor.cpp
    ${MODEM_SIMULATOR_ROOT}/command_parser.cpp
    ${MODEM_SIMULATOR_ROOT}/data_service.cpp
    ${MODEM_SIMULATOR_ROOT}/misc_service.cpp
    ${MODEM_SIMULATOR_ROOT}/modem_service.cpp
    ${MODEM_SIMULATOR_ROOT}/modem_simulator.cpp
    ${MODEM_SIMULATOR_ROOT}/network_service.cpp
    ${MODEM_SIMULATOR_ROOT}/nvram_config.cpp
    ${MODEM_SIMULATOR_ROOT}/pdu_parser.cpp
    ${MODEM_SIMULATOR_ROOT}/sim_service.cpp
    ${MODEM_SIMULATOR_ROOT}/sms_service.cpp
    ${MODEM_SIMULATOR_ROOT}/stk_service.cpp
    ${MODEM_SIMULATOR_ROOT}/sup_service.cpp
    ${MODEM_SIMULATOR_ROOT}/thread_looper.cpp
)
