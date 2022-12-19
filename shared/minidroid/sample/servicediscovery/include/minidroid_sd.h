#include <android/binder_auto_utils.h>
#include <string>

namespace bi {
namespace sd {

void setupRpcServer(ndk::SpAIBinder service, int port);

ndk::SpAIBinder getService(int cid, int port);

}  // namespace sd
}  // namespace bi
