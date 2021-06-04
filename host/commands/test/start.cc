#include "start.h"

#include <android-base/logging.h>
#include <gflags/gflags.h>

DEFINE_int32(start_flag, 2, "Test flag in start.cc");

int main(int argc, char** argv) {
  ::android::base::InitLogging(argv, android::base::StderrLogger);
  google::ParseCommandLineFlags(&argc, &argv, false);

  LOG(INFO) << "Starter::Run " << FLAGS_start_flag;
}
