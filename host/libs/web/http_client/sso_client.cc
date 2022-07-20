//
// Copyright (C) 2022 The Android Open Source Project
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

#include "host/libs/web/http_client/sso_client.h"

#include <sys/wait.h>

#include <iostream>
#include <regex>

#include "common/libs/fs/shared_fd.h"

namespace cuttlefish {
namespace http_client {
namespace {

constexpr char kSsoClientBin[] = "/usr/bin/sso_client";

class SsoClientBinImpl : public SsoClientBin {
 public:
  SsoClientBinImpl() {}

  void Exec(const ExecArgs& args) override {
    char** argv = new char*[4];
    argv[0] = const_cast<char*>(kSsoClientBin);
    argv[1] = const_cast<char*>("--dump_header");
    std::string url_flag = std::string("--url=") + args.url;
    argv[2] = const_cast<char*>(url_flag.c_str());
    argv[3] = nullptr;
    execv(kSsoClientBin, argv);
  }

  ~SsoClientBinImpl() {}
};

// Matches the sso_client output when it succeeds.
static std::regex stdout_regex(
    "HTTP/\\d+\\.\\d+\\s(\\d+)\\s\\w+\r\n" /* status */
    "(?:.+\r\n)+\r\n"                      /* headers */
    "(.+)?"                                /* body */
    "\n" /* new line added by the sso_client */);

}  // namespace

SsoClientBin::~SsoClientBin() = default;

SsoClient::SsoClient(SsoClientBin& sso_client_bin)
    : sso_client_bin_(sso_client_bin) {}

SsoClient::~SsoClient() {}

Result<HttpResponse<std::string>> SsoClient::GetToString(
    const std::string& url, const std::vector<std::string>&) {
  auto result = ExecSsoClient({url});
  CF_EXPECT(result.ok(), "`sso_client` failed: " << result.error().message());
  CF_EXPECT(std::regex_match(*result, stdout_regex),
            "Failed parsing sso_client output. Output:\n"
                << *result);
  std::smatch match;
  std::regex_search(*result, match, stdout_regex);
  long status_code = std::atol(match[1].str().data());
  std::string body = "";
  if (match.size() == 3) {
    body = match[2];
  }
  return HttpResponse<std::string>{body, status_code};
}

HttpResponse<std::string> SsoClient::PostToString(
    const std::string&, const std::string&, const std::vector<std::string>&) {
  return {"", 400};
};

HttpResponse<Json::Value> SsoClient::PostToJson(
    const std::string&, const std::string&, const std::vector<std::string>&) {
  return {Json::Value(), 400};
}

HttpResponse<Json::Value> SsoClient::PostToJson(
    const std::string&, const Json::Value&, const std::vector<std::string>&) {
  return {Json::Value(), 400};
}

HttpResponse<std::string> SsoClient::DownloadToFile(
    const std::string&, const std::string&, const std::vector<std::string>&) {
  return {"", 400};
}

HttpResponse<std::string> SsoClient::DownloadToString(
    const std::string&, const std::vector<std::string>&) {
  return {"", 400};
}

HttpResponse<Json::Value> SsoClient::DownloadToJson(
    const std::string&, const std::vector<std::string>&) {
  return {Json::Value(), 400};
}

HttpResponse<bool> SsoClient::DownloadToCallback(
    DataCallback, const std::string&, const std::vector<std::string>&) {
  return {false, 400};
}

HttpResponse<Json::Value> SsoClient::DeleteToJson(
    const std::string&, const std::vector<std::string>&) {
  return {Json::Value(), 400};
}

std::string SsoClient::UrlEscape(const std::string&) { return ""; }

Result<std::string> SsoClient::ExecSsoClient(
    const SsoClientBin::ExecArgs& args) {
  cuttlefish::SharedFD pfs[2];
  CF_EXPECT(SharedFD::Pipe(&pfs[0], &pfs[1]),
            "Create pipe failed: " << std::string(strerror(errno)));
  pid_t pid = fork();
  if (pid == 0) {
    if (pfs[1]->UNMANAGED_Dup2(1) == -1) {
      LOG(ERROR) << "`dup2` failed: " << pfs[1]->StrError();
      exit(EXIT_FAILURE);
    }
    if (pfs[1]->UNMANAGED_Dup2(2) == -1) {
      LOG(ERROR) << "`dup2` failed: " << pfs[1]->StrError();
      exit(EXIT_FAILURE);
    }
    sso_client_bin_.Exec(args);
    LOG(ERROR) << "`execv` failed: " << strerror(errno);
    exit(EXIT_FAILURE);
  }
  CF_EXPECT(pid > 0, "`fork` failed: " << std::string(strerror(errno)));
  int wstatus;
  int wait_ret = waitpid(pid, &wstatus, 0);
  CF_EXPECT(wait_ret == pid, "`wait` failed: " << std::string(strerror(errno)));
  pfs[1]->Close();
  std::vector<char> buffer;
  buffer.reserve(4096);
  ssize_t bytes_read = 0;
  do {
    std::vector<char> read_buffer;
    read_buffer.reserve(2048);
    bytes_read = pfs[0]->Read(read_buffer.data(), read_buffer.capacity());
    CF_EXPECT(bytes_read >= 0,
              "Failed to read the pipe read end: " << pfs[0]->StrError());
    buffer.insert(buffer.end(), read_buffer.begin(),
                  read_buffer.begin() + bytes_read);
  } while (bytes_read > 0);
  pfs[0]->Close();
  std::string stdout_str = std::string(buffer.data(), buffer.size());
  CF_EXPECT(WIFEXITED(wstatus) && WEXITSTATUS(wstatus) == 0, stdout_str);
  return stdout_str;
}

/* static */ std::unique_ptr<SsoClientBin> SsoClient::SsoClientBinImpl() {
  return std::unique_ptr<SsoClientBin>(new class SsoClientBinImpl());
}

}  // namespace http_client
}  // namespace cuttlefish
