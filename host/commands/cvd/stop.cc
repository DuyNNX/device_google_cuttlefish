#include "stop.h"

#include <android-base/logging.h>
#include <gflags/gflags.h>

namespace {
DEFINE_int32(stop_flag, 3, "Test flag in stop.cc");
}

int main(int argc, char** argv) {
  ::android::base::InitLogging(argv, android::base::StderrLogger);
  int first_arg = gflags::ParseCommandLineFlags(&argc, &argv, false);

  for (int i = first_arg; i < argc; i++) {
    LOG(INFO) << "stop arg: " << argv[i];
  }

  LOG(INFO) << "Stopper::Run " << FLAGS_stop_flag;
}
