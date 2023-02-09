//
// Copyright (C) 2019 The Android Open Source Project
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

#pragma once

#include <chrono>
#include <functional>
#include <memory>
#include <ostream>
#include <string>
#include <variant>

#include "host/libs/web/credential_source.h"
#include "host/libs/web/http_client/http_client.h"

namespace cuttlefish {

class Artifact {
 public:
  Artifact(const Json::Value&);
  Artifact(std::string name) : name_(std::move(name)) {}

  const std::string& Name() const { return name_; }
  size_t Size() const { return size_; }
  unsigned long LastModifiedTime() const { return last_modified_time_; }
  const std::string& Md5() const { return md5_; }
  const std::string& ContentType() const { return content_type_; }
  const std::string& Revision() const { return revision_; }
  unsigned long CreationTime() const { return creation_time_; }
  unsigned int Crc32() const { return crc32_; }

 private:
  std::string name_;
  size_t size_;
  unsigned long last_modified_time_;
  std::string md5_;
  std::string content_type_;
  std::string revision_;
  unsigned long creation_time_;
  unsigned int crc32_;
};

struct DeviceBuild {
  DeviceBuild(std::string id, std::string target)
      : id(std::move(id)), target(std::move(target)) {}

  std::string id;
  std::string target;
  std::string product;
};

std::ostream& operator<<(std::ostream&, const DeviceBuild&);

struct DirectoryBuild {
  // TODO(schuffelen): Support local builds other than "eng"
  DirectoryBuild(std::vector<std::string> paths, std::string target);

  std::vector<std::string> paths;
  std::string target;
  std::string id;
  std::string product;
};

std::ostream& operator<<(std::ostream&, const DirectoryBuild&);

using Build = std::variant<DeviceBuild, DirectoryBuild>;

std::ostream& operator<<(std::ostream&, const Build&);

class BuildApi {
 public:
  BuildApi(HttpClient&, CredentialSource*);
  BuildApi(HttpClient&, CredentialSource*,
           const std::chrono::seconds retry_period, std::string api_key);
  ~BuildApi() = default;

  Result<std::string> LatestBuildId(const std::string& branch,
                                    const std::string& target);

  Result<std::string> BuildStatus(const DeviceBuild&);

  Result<std::string> ProductName(const DeviceBuild&);

  Result<void> ArtifactToCallback(const DeviceBuild& build,
                                  const std::string& artifact,
                                  HttpClient::DataCallback callback);

  Result<std::string> DownloadFile(const Build& build,
                                   const std::string& target_directory,
                                   const std::string& artifact_name);

  Result<std::string> DownloadFileWithBackup(
      const Build& build, const std::string& target_directory,
      const std::string& target_filename, const std::string& artifact_name,
      const std::string& backup_artifact_name);

  // TODO CJR:  Unsure if I like this usage since ArtifactToBuild is a static
  // method
  //  give it some thought, maybe I move it back when I refactor to do all the
  //  `ArgumentToBuild` calls at once
  //  or, maybe I make ArgumentToBuild a BuildApi:: method to privatize this var
  std::chrono::seconds retry_period;

 private:
  Result<std::vector<std::string>> Headers();

  Result<std::vector<Artifact>> Artifacts(
      const DeviceBuild& build,
      const std::vector<std::string> artifact_filenames);

  Result<std::vector<Artifact>> Artifacts(const DirectoryBuild& build,
                                          const std::vector<std::string>);

  Result<std::vector<Artifact>> Artifacts(
      const Build& build, const std::vector<std::string> artifact_filenames) {
    auto res = std::visit(
        [this, &artifact_filenames](auto&& arg) {
          return Artifacts(arg, artifact_filenames);
        },
        build);
    return CF_EXPECT(std::move(res));
  }

  Result<void> ArtifactToFile(const DeviceBuild& build,
                              const std::string& artifact,
                              const std::string& path);

  Result<void> ArtifactToFile(const DirectoryBuild& build,
                              const std::string& artifact,
                              const std::string& path);

  Result<void> ArtifactToFile(const Build& build, const std::string& artifact,
                              const std::string& path) {
    auto res = std::visit(
        [this, &artifact, &path](auto&& arg) {
          return ArtifactToFile(arg, artifact, path);
        },
        build);
    CF_EXPECT(std::move(res));
    return {};
  }

  HttpClient& http_client;
  CredentialSource* credential_source;
  std::string api_key_;
};

Result<Build> ArgumentToBuild(BuildApi& api, const std::string& arg,
                              const std::string& default_build_target);
std::tuple<std::string, std::string> GetBuildIdAndTarget(const Build& build);

}  // namespace cuttlefish
