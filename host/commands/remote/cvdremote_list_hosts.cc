#include "iostream"

#include "android-base/logging.h"
#include "gflags/gflags.h"

#include "host/commands/remote/remote.h"
#include "host/libs/web/http_client/sso_client.h"

DEFINE_string(service_url, "", "cloud orchestration service url");
DEFINE_string(zone, "us-central1-b", "cloud zone");

namespace cuttlefish {
namespace {

int Main(int argc, char** argv) {
  gflags::ParseCommandLineFlags(&argc, &argv, true);
  if (FLAGS_service_url == "") {
    LOG(ERROR) << "Missing host-url flag";
    return -1;
  }
  auto sso_client_bin = http_client::SsoClient::SsoClientBinImpl();
  auto sso_client =
      std::unique_ptr<HttpClient>(new http_client::SsoClient(*sso_client_bin));
  CloudOrchestratorApi api(FLAGS_service_url, FLAGS_zone, *sso_client);
  auto result = api.ListHosts();
  if (!result.ok()) {
    LOG(ERROR) << result.error().message();
  } else {
    std::cout << result->toStyledString() << std::endl;
  }
  return 0;
}

}  // namespace
}  // namespace cuttlefish

int main(int argc, char** argv) { return cuttlefish::Main(argc, argv); }
