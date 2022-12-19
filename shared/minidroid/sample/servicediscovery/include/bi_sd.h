#include <android/binder_auto_utils.h>
#include <string>

namespace bi {
namespace sd {

void setupRpcServer(ndk::SpAIBinder service, std::string service_name,
                    int port);

ndk::SpAIBinder getService(int cid, int port);

ndk::SpAIBinder getService(std::string service_name);

}  // namespace sd
}  // namespace bi
