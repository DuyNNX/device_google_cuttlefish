// Copyright 2016 The Android Open Source Project
//
// This software is licensed under the terms of the GNU General Public
// License version 2, as published by the Free Software Foundation, and
// may be copied, distributed, and modified under those terms.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.

#include "StringParse.h"

#include <assert.h>
#include <locale.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace cuttlefish {
namespace {

extern "C" int SscanfWithCLocale(const char* string, const char* format, ...) {
  va_list args;
  va_start(args, format);
  const int res = ::vsscanf(string, format, args);
  va_end(args);
  return res;
}
}  // namespace
}  // namespace cuttlefish