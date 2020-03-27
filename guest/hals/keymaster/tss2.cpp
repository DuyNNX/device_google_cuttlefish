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

#include "tss2.h"

#include "tss2/tss2_rc.h"

namespace tpm {

void TctiDeleter::operator()(TSS2_TCTI_CONTEXT* tcti) {
  if (tcti) {
    auto finalizer = TSS2_TCTI_FINALIZE(tcti);
    if (finalizer) {
      finalizer(tcti);
    }
    ::operator delete(tcti);
  }
}

ManagedTcti CreateManagedTcti(const std::string& conf) {
  size_t size;
  Tss2_Tcti_Device_Init(nullptr, &size, nullptr);

  TSS2_TCTI_CONTEXT* tcti = (TSS2_TCTI_CONTEXT*) ::operator new(size);
  const char* conf_cstr = conf == "" ? nullptr : conf.c_str();
  auto rc = Tss2_Tcti_Device_Init(tcti, &size, conf_cstr);

  if (rc == TSS2_RC_SUCCESS) {
    return ManagedTcti(tcti);
  }

  ::operator delete(tcti);
  LOG(ERROR) << "Tss2_Tcti_Device_Init failed with " << rc
             << " (" << Tss2_RC_Decode(rc) << ")";
  return {};
}

void EsysDeleter::operator()(ESYS_CONTEXT* context) {
  if (context) {
    Esys_Finalize(&context);
  }
}

ManagedEsys CreateManagedEsys(TSS2_TCTI_CONTEXT* tcti, TSS2_ABI_VERSION* abiVersion) {
  ESYS_CONTEXT* context;

  auto rc = Esys_Initialize(&context, tcti, abiVersion);

  if (rc == TSS2_RC_SUCCESS) {
    return ManagedEsys(context);
  }
  LOG(ERROR) << "Esys_Initialize failed with " << rc
             << " (" << Tss2_RC_Decode(rc) << ")";
  return {};
}

ScopedHandle::ScopedHandle() : context_(nullptr), handle_(ESYS_TR_NONE) {
}

ScopedHandle::ScopedHandle(ESYS_CONTEXT* context, ESYS_TR handle) {
  context_ = context;
  handle_ = handle;
}

ScopedHandle::ScopedHandle(ScopedHandle&& other) {
  context_ = other.context_;
  handle_ = other.handle_;
  other.WipeReferences();
}

ScopedHandle::~ScopedHandle() {
  FreeResources();
}

ScopedHandle& ScopedHandle::operator=(ScopedHandle&& other) {
  FreeResources();
  context_ = other.context_;
  handle_ = other.handle_;
  other.WipeReferences();
  return *this;
}

void ScopedHandle::WipeReferences() {
  context_ = nullptr;
  handle_ = ESYS_TR_NONE;
}

void ScopedHandle::FreeResources() {
  if (handle_ == ESYS_TR_NONE) {
    return;
  }
  auto rc = Esys_FlushContext(context_, handle_);
  if (rc != TSS2_RC_SUCCESS) {
    LOG(ERROR) << "Esys_FlushContext failed with code " << rc
               << " (" << Tss2_RC_Decode(rc) << ")";
  }
}

ScopedHandle::operator bool() const {
  return handle_ != ESYS_TR_NONE;
}

ESYS_TR ScopedHandle::get() const {
  return handle_;
}

} // namespace tpm
