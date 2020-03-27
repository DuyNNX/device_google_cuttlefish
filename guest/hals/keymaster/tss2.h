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

} // namespace tpm
