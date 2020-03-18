//
// Copyright (C) 2020 The Android Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include <ctime>
#include <string>

#include "pdu_parser.h"

namespace cvd {

/**
 * PDU format:
 *         SCA    PDU-Type   MR         OA            PID    DCS   VP    UDL    UD
 * bytes: 1-12      1        1         2-12            1      1     0     1    0-140
 * eg.     00       21       00   0B 91 5155255155F4   00     00          0C  AB58AD56ABC962B55A8D06
 */
bool PDUParser::DecodePDU(std::string& pdu) {
  if (pdu.empty()) {
    return false;
  }

  std::string temp;
  std::string_view pdu_view = pdu;
  size_t pos = 0;
  int max_pdu_length = pdu.size();

  pdu_type_ = pdu_view.substr(2, 2);

  /* 1. Smsc Address: 6 bytes */
  smsc_address_ = pdu_view.substr(0, 6);
  pos += 6;

  /* 2. Originator Address Length: 1 byte */
  temp = pdu_view.substr(pos, 2);
  int oa_length = Hex2ToByte(temp);
  if (oa_length & 1) oa_length += 1;

  /* Check Smsc Address + OA Length(2) + Type(2) + OA number */
  if ((pos + oa_length + 4) > max_pdu_length) {
    return false;
  }

  /* 3. Originator Address including OA length */
  originator_address_ = pdu_view.substr(pos, (oa_length + 4));
  pos += (oa_length + 4);

  /* 4. Protocol ID: 2 bytes */
  protocol_id_ = pdu_view.substr(pos, 2);
  pos += 2;
  if (pos > max_pdu_length) {
    return false;
  }

  /* 5. Data Code Scheme: 2 bytes */
  data_code_scheme_ = pdu_view.substr(pos, 2);
  pos += 2;
  if (pos > max_pdu_length) {
    return false;
  }

  /* 6. User Data including UDL */
  user_data_ = pdu_view.substr(pos);

  return true;
}

std::string PDUParser::CreatePDU() {
  std::string pdu = "00";

  if (pdu_type_ == "41") {
    pdu += "60";
  } else {
    pdu += "20";
  }

  pdu += originator_address_ + protocol_id_ + data_code_scheme_;

  pdu += GetCurrentTimeStamp();;
  pdu += user_data_;
  return pdu;
}

std::string PDUParser::CreateRemotePDU(std::string& host_port) {
  if (host_port.size() != 4) {
    return "";
  }

  std::string pdu = smsc_address_;

  // Remove the remote port
  std::string number = GetPhoneNumberFromAddress();
  auto new_phone_number = number.substr(0, number.size() - 4);;
  new_phone_number.append(host_port);
  if (new_phone_number.size() & 1) {
    new_phone_number.append("F");
  }

  // Add OA length and type
  pdu += originator_address_.substr(0,
      originator_address_.size() - new_phone_number .size());
  pdu += BCDToString(new_phone_number);   // Add local host port
  pdu += protocol_id_;
  pdu += data_code_scheme_;
  pdu += user_data_;

  return pdu;
}

std::string PDUParser::GetPhoneNumberFromAddress() {
  /* Skip OA length and type */
  std::string address;
  if (originator_address_.size() == 18) {
    address = originator_address_.substr(6);
  } else {
    address = originator_address_.substr(4);
  }

  return BCDToString(address);
}

int PDUParser::HexCharToInt(char c) {
  if (c >= '0' && c <= '9') return (c - '0');
  if (c >= 'A' && c <= 'F') return (c - 'A' + 10);
  if (c >= 'a' && c <= 'f') return (c - 'a' + 10);

  return -1;  // Invalid hex char
}

int PDUParser::Hex2ToByte(const std::string& hex) {
  int  hi = HexCharToInt(hex[0]);
  int  lo = HexCharToInt(hex[1]);

  if (hi < 0 || lo < 0) {
    return -1;
  }

  return ( (hi << 4) | lo );
}

std::string PDUParser::IntToHexString(int value) {
  int  hi = value / 10;
  int  lo = value % 10;
  return std::to_string(lo) + std::to_string(hi);
}

std::string PDUParser::BCDToString(std::string& data) {
  std::string dst;
  if (data.empty()) {
    return "";
  }
  int length = data.size();
  if (length & 1) {  /* Must be even */
    return "";
  }
  for (int i = 0; i < length; i += 2) {
    dst += data[i + 1];
    dst += data[i];
  }

  if (dst[length -1] == 'F') {
    dst.replace(length -1, length, "\0");
  }
  return dst;
}

std::string PDUParser::GetCurrentTimeStamp() {
  std::string time_stamp;
  auto now = std::time(0);

  auto local_time = *std::localtime(&now);
  auto gm_time = *std::gmtime(&now);

  auto t_local_time = std::mktime(&local_time);
  auto t_gm_time = std::mktime(&gm_time);

  auto tzdiff = (int)std::difftime(t_local_time, t_gm_time) / (60 * 60);

  time_stamp += IntToHexString(local_time.tm_year % 100);
  time_stamp += IntToHexString(local_time.tm_mon + 1);
  time_stamp += IntToHexString(local_time.tm_mday);
  time_stamp += IntToHexString(local_time.tm_hour);
  time_stamp += IntToHexString(local_time.tm_min);
  time_stamp += IntToHexString(local_time.tm_sec);
  time_stamp += IntToHexString(tzdiff);

  return time_stamp;
}

};// namespace cvd
