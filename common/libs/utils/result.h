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

#pragma once

#include <type_traits>

#include <android-base/result.h>

#include "common/libs/utils/files.h"

namespace cuttlefish {

using android::base::Error;
using android::base::Result;

/**
 * Error return macro that includes the location in the file in the error
 * message.
 *
 * Example usage:
 *
 *     if (mkdir(path.c_str()) != 0) {
 *       return CF_ERR() << "mkdir(\"" << path << "\") failed: "
 *                       << strerror(errno);
 *     }
 *
 * This will return an error with the text
 *
 *      at file.cpp:50:Result<std::string> MyFunction(): mkdir(...) failed: ...
 */
#define CF_ERR()                                                    \
  android::base::Error() << " at " << cpp_basename(__FILE__) << ":" \
                         << __LINE__ << ":" << __PRETTY_FUNCTION__ << ": "

template <typename T>
typename std::conditional_t<std::is_void_v<T>, bool, T>
VoidSafeResultDereference(const Result<T>& result) {
  if constexpr (std::is_void<T>::value) {
    return result.ok();
  } else {
    return *result;
  }
}

template <typename T>
typename std::conditional_t<std::is_void_v<T>, bool, T>
VoidSafeResultDereference(Result<T>&& result) {
  if constexpr (std::is_void<T>::value) {
    return result.ok();
  } else {
    return std::move(result.value());
  }
}

/**
 * Error propagation macro that can be used as an expression.
 *
 * If the first argument is a result representing a successful operation, the
 * expression will have the value of the type inside the result. If the first
 * argument is a result representing an unsuccessful operation, this macro will
 * return from the function with an error result that includes both the inner
 * result text, the location of the macro invocation, and additional details
 * given in the second argument. This assumes the macro is invoked in a function
 * that also returns an android::base::Result.
 *
 * Example usage:
 *
 *     Result<std::string> CreateTempDir();
 *
 *     Result<std::string> CreatePopulatedTempDir() {
 *       std::string dir = CF_EXPECT(CreateTempDir(), "Failed to create dir");
 *       // Do something with dir
 *       return dir;
 *     }
 *
 * If CreateTempDir fails, the function will returna Result with an error
 * message that looks like
 *
 *      at file.cpp:81:Result<std::string> CreatePopulatedTempDir(): ...
 *      at otherfile.cpp:50:Result<std::string> CreateTempDir(): Internal error
 */
#define CF_EXPECT(result, msg)                          \
  ({                                                    \
    if (!result.ok()) {                                 \
      return CF_ERR() << msg << "\n" << result.error(); \
    };                                                  \
    VoidSafeResultDereference(result);                  \
  })

}  // namespace cuttlefish
