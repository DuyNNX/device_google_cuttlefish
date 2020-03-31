#pragma once
#include <string>

namespace cvd {

class CommandParser {
public:
  explicit CommandParser(std::string command) : command_(command) {};

  void SkipPrefix() {
    auto pos = command_.find('=');
    if (pos != std::string::npos) {
      command_ = command_.substr(pos + 1);
    }
  }

  void SkipComma() {
    auto pos = command_.find(',');
    if (pos != std::string::npos) {
      command_ = command_.substr(pos + 1);
    }
  }

  void SkipWhiteSpace() {
    auto pos = command_.find(' ');
    if (pos != std::string::npos) {
      command_ = command_.substr(pos + 1);
    }
  }

  std::string GetNextStr() {
    auto fpos = command_.find('\"');
    if (fpos == std::string::npos) {
      return {};
    }

    auto spos = command_.find('\"', fpos + 1);
    if (spos == std::string::npos) {
      return {};
    }

    auto str = command_.substr(fpos + 1, (spos - fpos + 1));
    command_ = command_.substr(spos + 1);
    return str;
  }

  std::string GetNextStrWithCommaSepr() {
    std::string str;
    auto pos = command_.find(',');
    if (pos == std::string::npos) {
      str = command_;
      command_.clear();
    } else {
      str = command_.substr(0, pos);
      command_ = command_.substr(pos + 1);
    }
    return str;
  }

  int GetNextInt() {
    if (command_.empty()) {
      return -1;
    }

    int value = -1;
    auto pos = command_.find(',');
    if (pos == std::string::npos) {
      value = std::stoi(command_);
      command_.clear();
    } else {
      value = std::stoi(command_.substr(0, pos));
      command_ = command_.substr(pos + 1);
    }
    return value;
  }

  const std::string* operator->() const {
    return &command_;
  }

  const std::string& operator*() const {
    return command_;
  }

  bool operator==(const std::string &rhs) const {
    return command_ == rhs;
  }

  bool operator!=(const std::string &rhs) const {
    return command_ != rhs;
  }

  std::string::reference& operator[](int index) {
    return command_[index];
  }

private:
  std::string command_;
};


};  // namespace cvd
