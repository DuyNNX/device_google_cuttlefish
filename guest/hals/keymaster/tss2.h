#include <memory>
#include <string>

#include <android-base/logging.h>
#include "tss2/tss2_esys.h"
#include "tss2/tss2_tcti_device.h"

namespace tpm {

struct TctiDeleter {
  void operator()(TSS2_TCTI_CONTEXT* tcti);
};

using ManagedTcti = std::unique_ptr<TSS2_TCTI_CONTEXT, TctiDeleter>;

ManagedTcti CreateManagedTcti(const std::string& conf);

struct EsysDeleter {
  void operator()(ESYS_CONTEXT* context);
};

using ManagedEsys = std::unique_ptr<ESYS_CONTEXT, EsysDeleter>;

ManagedEsys CreateManagedEsys(TSS2_TCTI_CONTEXT* tcti, TSS2_ABI_VERSION* abiVersion);

class ScopedHandle {
  public:
    ScopedHandle();
    ScopedHandle(ESYS_CONTEXT* context, ESYS_TR handle);
    ~ScopedHandle();
    ScopedHandle(const ScopedHandle&) = delete;
    ScopedHandle(ScopedHandle&&);
    ScopedHandle& operator=(const ScopedHandle&) = delete;
    ScopedHandle& operator=(ScopedHandle&&);

    operator bool() const;
    ESYS_TR get() const;
  private:
    void FreeResources();
    void WipeReferences();

    ESYS_CONTEXT* context_;
    ESYS_TR handle_;
};

} // namespace tpm
