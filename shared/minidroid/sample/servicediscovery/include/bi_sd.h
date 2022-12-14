#include <android/binder_ibinder.h>
#include <string>

namespace bi {
namespace sd {

void setupRpcServer(AIBinder* service, std::string service_name, int port);

AIBinder* getService(int cid, int port);

}  // namespace sd
}  // namespace bi
