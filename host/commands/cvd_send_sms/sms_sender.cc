#include "host/commands/cvd_send_sms/sms_sender.h"

#include <algorithm>
#include <codecvt>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <map>
#include <vector>

#include "android-base/logging.h"
#include "common/libs/fs/shared_fd.h"

namespace cuttlefish {

SmsSender::SmsSender(SharedFD modem_simulator_client_fd)
    : modem_simulator_client_fd_(modem_simulator_client_fd) {}

bool SmsSender::Send(std::string content) {
  if (!modem_simulator_client_fd_->IsOpen()) {
    LOG(ERROR) << "Failed to connect to remote modem simulator, error: "
               << modem_simulator_client_fd_->StrError();
    return false;
  } else {
    PDUFormatBuilder builder;
    builder.SetUserData(content);
    std::string pdu_format_str = builder.Build();
    if (pdu_format_str.empty()) {
      return false;
    } else if (modem_simulator_client_fd_->Write(pdu_format_str.data(),
                                                 pdu_format_str.size()) < 0) {
      LOG(ERROR) << "Error writing to socket: "
                 << modem_simulator_client_fd_->StrError();
      return false;
    }
    return true;
  }
}

void SmsSender::PDUFormatBuilder::SetUserData(std::string user_data) {
  user_data_ = user_data;
}

std::string SmsSender::PDUFormatBuilder::Build() {
  if (user_data_.empty()) {
    LOG(ERROR) << "Empty user data.";
    return "";
  }
  // Convert to wstring as the user data could contain multi-byte characters.
  std::wstring wuser_data =
      std::wstring_convert<std::codecvt_utf8<wchar_t>, wchar_t>{}.from_bytes(
          user_data_);
  if (wuser_data.length() > 160) {
    LOG(ERROR) << "Invalid user data as it has more than 160 characters: "
               << user_data_;
    return "";
  }
  std::string encoded = _7bitEncode(wuser_data);
  if (encoded.empty()) {
    return "";
  }
  std::stringstream ss;
  ss << "REM0AT+REMOTESMS=0001000B916105214365F70000";
  ss << std::setfill('0') << std::setw(2) << std::hex << wuser_data.length()
     << encoded << '\r';
  return ss.str();
}

// 3GPP TS 23.038 V9.1.1 section 6.2.1 - GSM 7 bit Default Alphabet
// https://www.etsi.org/deliver/etsi_ts/123000_123099/123038/09.01.01_60/ts_123038v090101p.pdf
// clang-format off
static const std::vector<std::string> kGSM7BitDefaultAlphabet = {
  "@", "£", "$", "¥", "è", "é", "ù", "ì", "ò", "Ç", "\n", "Ø", "ø", "\r", "Å", "å", 
  "Δ", "_", "Φ", "Γ", "Λ", "Ω", "Π", "Ψ", "Σ", "Θ", "Ξ", u8"\uffff" /*ESC*/, "Æ", "æ", "ß", "É",
  " ", "!", "\"", "#", "¤", "%", "&", "'", "(", ")", "*", "+", ",", "-", ".", "/",
  "0", "1", "2", "3", "4", "5", "6", "7", "8", "9", ":", ";", "<", "=", ">", "?", 
  "¡", "A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K", "L", "M", "N", "O",
  "P", "Q", "R", "S", "T", "U", "V", "W", "X", "Y", "Z", "Ä", "Ö", "Ñ", "Ü", "§",                                                                                                                                                      
  "¿", "a", "b", "c", "d", "e", "f", "g", "h", "i", "j", "k", "l", "m", "n", "o", 
  "p", "q", "r", "s", "t", "u", "v", "w", "x", "y", "z", "ä", "ö", "ñ", "ü", "à",  
};
// clang-format on

std::string SmsSender::PDUFormatBuilder::_7bitEncode(std::wstring input) {
  std::wstring_convert<std::codecvt_utf8<wchar_t>> conv1;
  size_t octects_size = input.length() - (input.length() / 8);
  std::byte octects[octects_size];
  std::byte* octects_index = octects;
  int bits_to_write_in_prev_octect = 0;
  for (std::wstring::iterator input_it = input.begin(); input_it != input.end();
       input_it++) {
    std::string character = conv1.to_bytes(*input_it);
    auto found_it = std::find(kGSM7BitDefaultAlphabet.begin(),
                              kGSM7BitDefaultAlphabet.end(), character);
    if (found_it == kGSM7BitDefaultAlphabet.end()) {
      LOG(ERROR) << "Character: " << character
                 << " does not exist in GSM 7 bit Default Alphabet";
      return "";
    }
    std::byte _7bit_code =
        (std::byte)std::distance(kGSM7BitDefaultAlphabet.begin(), found_it);
    if (input_it != input.begin()) {
      std::byte prev_octect_value = *(octects_index - 1);
      // Writes the corresponding lowest part in the previous octect.
      *(octects_index - 1) =
          _7bit_code << (8 - bits_to_write_in_prev_octect) | prev_octect_value;
    }
    if (bits_to_write_in_prev_octect < 7) {
      // Writes the remaining highest part in the current octect.
      *octects_index = _7bit_code >> bits_to_write_in_prev_octect;
      bits_to_write_in_prev_octect++;
      octects_index++;
    } else {  // bits_to_write_in_prev_octect == 7
      // The 7 bits of the current character were fully packed into the
      // previous octect.
      bits_to_write_in_prev_octect = 0;
    }
  }
  std::stringstream result;
  for (int i = 0; i < octects_size; i++) {
    result << std::setfill('0') << std::setw(2) << std::hex
           << std::to_integer<int>(octects[i]);
  }
  return result.str();
}

}  // namespace cuttlefish
