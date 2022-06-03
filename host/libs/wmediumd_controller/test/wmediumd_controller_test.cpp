#include <android-base/logging.h>
#include <gtest/gtest.h>

#include "host/libs/config/cuttlefish_config.h"
#include "host/libs/wmediumd_controller/wmediumd_api_protocol.h"
#include "host/libs/wmediumd_controller/wmediumd_controller.h"

class WmediumdControllerTest : public ::testing::Test {
 protected:
  void SetUp() override {
    auto cuttlefishConfig = cuttlefish::CuttlefishConfig::Get();
    ASSERT_TRUE(cuttlefishConfig != nullptr);
    auto wmediumdApiServerPath = cuttlefishConfig->wmediumd_api_server_socket();
    client_ = cuttlefish::WmediumdController::New(wmediumdApiServerPath);
    ASSERT_TRUE(client_ != nullptr);
  }

  std::vector<wmediumd_station_info> GetStations() {
    auto result = client_->GetStations();
    // ASSERT_TRUE(result);
    auto stationList = result->GetStations();

    return stationList;
  }

  std::unique_ptr<cuttlefish::WmediumdController> client_;
};

TEST_F(WmediumdControllerTest, SetPosition) {
  auto stationList = GetStations();
  ASSERT_FALSE(stationList.empty());
  auto station = stationList.at(0);

  client_->SetPosition(cuttlefish::MacToString(station.addr), station.x + 1.0,
                       station.y + 1.0);

  auto modifiedStationList = GetStations();
  ASSERT_FALSE(modifiedStationList.empty());
  auto modifiedStation = modifiedStationList.at(0);

  // Restore position after test
  client_->SetPosition(cuttlefish::MacToString(station.addr), station.x,
                       station.y);

  EXPECT_EQ(modifiedStation.x, station.x + 1.0);
  EXPECT_EQ(modifiedStation.y, station.y + 1.0);
}