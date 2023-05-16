//
// Copyright (C) 2019 The Android Open Source Project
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

#include <sys/mount.h>
#include <sys/prctl.h>

#include <fstream>
#include <iostream>
#include <sstream>
#include <unordered_set>

#include <android-base/file.h>
#include <android-base/logging.h>
#include <android-base/parseint.h>
#include <gflags/gflags.h>
#include <perfetto/base/task_runner.h>
#include <perfetto/ext/tracing/core/consumer.h>
#include <perfetto/trace/track_event/process_descriptor.gen.h>
#include <perfetto/tracing.h>
#include <protos/perfetto/config/interceptor_config.gen.h>
#include <protos/perfetto/config/sys_stats/sys_stats_config.gen.h>
#include "common/libs/utils/contains.h"
#include "perfetto/config/ftrace/ftrace_config.gen.h"
#include "perfetto/ext/base/scoped_file.h"
#include "perfetto/ext/base/unix_task_runner.h"
#include "perfetto/ext/tracing/core/trace_packet.h"
#include "perfetto/ext/tracing/ipc/consumer_ipc_client.h"

#include "common/libs/fs/shared_buf.h"
#include "common/libs/fs/shared_fd.h"
#include "common/libs/utils/files.h"
#include "common/libs/utils/subprocess.h"
#include "host/commands/assemble_cvd/flags_defaults.h"
#include "host/commands/start/filesystem_explorer.h"
#include "host/commands/start/flag_forwarder.h"
#include "host/commands/start/trace_categories.h"
#include "host/libs/config/cuttlefish_config.h"
#include "host/libs/config/fetcher_config.h"
#include "host/libs/config/host_tools_version.h"
#include "host/libs/config/instance_nums.h"
/**
 * If stdin is a tty, that means a user is invoking launch_cvd on the command
 * line and wants automatic file detection for assemble_cvd.
 *
 * If stdin is not a tty, that means launch_cvd is being passed a list of files
 * and that list should be forwarded to assemble_cvd.
 *
 * Controllable with a flag for extraordinary scenarios such as running from a
 * daemon which closes its own stdin.
 */
DEFINE_bool(run_file_discovery, CF_DEFAULTS_RUN_FILE_DISCOVERY,
            "Whether to run file discovery or get input files from stdin.");
DEFINE_int32(num_instances, CF_DEFAULTS_NUM_INSTANCES,
             "Number of Android guests to launch");
DEFINE_string(report_anonymous_usage_stats,
              CF_DEFAULTS_REPORT_ANONYMOUS_USAGE_STATS,
              "Report anonymous usage "
              "statistics for metrics collection and analysis.");
DEFINE_int32(
    base_instance_num, CF_DEFAULTS_BASE_INSTANCE_NUM,
    "The instance number of the device created. When `-num_instances N`"
    " is used, N instance numbers are claimed starting at this number.");
DEFINE_string(instance_nums, CF_DEFAULTS_INSTANCE_NUMS,
              "A comma-separated list of instance numbers "
              "to use. Mutually exclusive with base_instance_num.");
DEFINE_string(verbosity, CF_DEFAULTS_VERBOSITY,
              "Console logging verbosity. Options are VERBOSE,"
              "DEBUG,INFO,WARNING,ERROR");
DEFINE_string(file_verbosity, CF_DEFAULTS_FILE_VERBOSITY,
              "Log file logging verbosity. Options are VERBOSE,DEBUG,INFO,"
              "WARNING,ERROR");
DEFINE_bool(use_overlay, CF_DEFAULTS_USE_OVERLAY,
            "Capture disk writes an overlay. This is a "
            "prerequisite for powerwash_cvd or multiple instances.");
DEFINE_bool(share_sched_core, CF_DEFAULTS_SHARE_SCHED_CORE,
            "Enable sharing cores between Cuttlefish processes.");
DEFINE_bool(track_host_tools_crc, CF_DEFAULTS_TRACK_HOST_TOOLS_CRC,
            "Track changes to host executables");
DEFINE_string(
    trace, CF_DEFAULTS_TRACE,
    "Produce perfetto trace. Can include \"host\", \"mount\", and/or \"sudo\"");

namespace {

void ShareSchedCore() {
  // Address ~32% performance penalty introduced with CONFIG_SCHED_CORE=y.
  // Allowing co-scheduling reduces the performance penalty to ~16% on
  // n2-standard-4 instances at best.
#ifndef PR_SCHED_CORE
#define PR_SCHED_CORE 62
#endif
#ifndef PR_SCHED_CORE_CREATE
#define PR_SCHED_CORE_CREATE 1
#endif
#ifndef PR_SCHED_CORE_SCOPE_PROCESS_GROUP
#define PR_SCHED_CORE_SCOPE_PROCESS_GROUP 2
#endif
  int sched = prctl(PR_SCHED_CORE, PR_SCHED_CORE_CREATE, getpid(),
                    PR_SCHED_CORE_SCOPE_PROCESS_GROUP, 0);
  if (sched != 0) {
    PLOG(VERBOSE) << "Failed to apply co-scheduling policy. If the kernel has"
                  << " CONFIG_SCHED_CORE=y, may be performance penalties.";
  } else {
    LOG(VERBOSE) << "Applied PR_SCHED_CORE co-scheduling policy";
  }
}

std::string SubtoolPath(const std::string& subtool_base) {
  auto my_own_dir = android::base::GetExecutableDirectory();
  std::stringstream subtool_path_stream;
  subtool_path_stream << my_own_dir << "/" << subtool_base;
  auto subtool_path = subtool_path_stream.str();
  if (my_own_dir.empty() || !cuttlefish::FileExists(subtool_path)) {
    return cuttlefish::HostBinaryPath(subtool_base);
  }
  return subtool_path;
}

std::string kAssemblerBin = SubtoolPath("assemble_cvd");
std::string kRunnerBin = SubtoolPath("run_cvd");

cuttlefish::Subprocess StartAssembler(cuttlefish::SharedFD assembler_stdin,
                               cuttlefish::SharedFD assembler_stdout,
                               const std::vector<std::string>& argv) {
  cuttlefish::Command assemble_cmd(kAssemblerBin);
  for (const auto& arg : argv) {
    assemble_cmd.AddParameter(arg);
  }
  if (assembler_stdin->IsOpen()) {
    assemble_cmd.RedirectStdIO(cuttlefish::Subprocess::StdIOChannel::kStdIn, assembler_stdin);
  }
  assemble_cmd.RedirectStdIO(cuttlefish::Subprocess::StdIOChannel::kStdOut, assembler_stdout);
  return assemble_cmd.Start();
}

cuttlefish::Subprocess StartRunner(cuttlefish::SharedFD runner_stdin,
                                   const std::vector<std::string>& argv,
                                   int instance_num) {
  cuttlefish::Command run_cmd(kRunnerBin);
  run_cmd.AddEnvironmentVariable(cuttlefish::kCuttlefishInstanceEnvVarName,
                                 std::to_string(instance_num));
  for (const auto& arg : argv) {
    run_cmd.AddParameter(arg);
  }
  run_cmd.RedirectStdIO(cuttlefish::Subprocess::StdIOChannel::kStdIn, runner_stdin);
  return run_cmd.Start();
}

void WriteFiles(cuttlefish::FetcherConfig fetcher_config, cuttlefish::SharedFD out) {
  std::stringstream output_streambuf;
  for (const auto& file : fetcher_config.get_cvd_files()) {
    output_streambuf << file.first << "\n";
  }
  std::string output_string = output_streambuf.str();
  int written = cuttlefish::WriteAll(out, output_string);
  if (written < 0) {
    LOG(FATAL) << "Could not write file report (" << strerror(out->GetErrno())
               << ")";
  }
}

std::string ValidateMetricsConfirmation(std::string use_metrics) {
  if (use_metrics == "") {
    if (cuttlefish::CuttlefishConfig::ConfigExists()) {
      auto config = cuttlefish::CuttlefishConfig::Get();
      if (config) {
        if (config->enable_metrics() == cuttlefish::CuttlefishConfig::kYes) {
          use_metrics = "y";
        } else if (config->enable_metrics() == cuttlefish::CuttlefishConfig::kNo) {
          use_metrics = "n";
        }
      }
    }
  }

  std::cout << "===================================================================\n";
  std::cout << "NOTICE:\n\n";
  std::cout << "By using this Android Virtual Device, you agree to\n";
  std::cout << "Google Terms of Service (https://policies.google.com/terms).\n";
  std::cout << "The Google Privacy Policy (https://policies.google.com/privacy)\n";
  std::cout << "describes how Google handles information generated as you use\n";
  std::cout << "Google Services.";
  char ch = !use_metrics.empty() ? tolower(use_metrics.at(0)) : -1;
  if (ch != 'n') {
    if (use_metrics.empty()) {
      std::cout << "\n===================================================================\n";
      std::cout << "Automatically send diagnostic information to Google, such as crash\n";
      std::cout << "reports and usage data from this Android Virtual Device. You can\n";
      std::cout << "adjust this permission at any time by running\n";
      std::cout << "\"launch_cvd -report_anonymous_usage_stats=n\". (Y/n)?:";
    } else {
      std::cout << " You can adjust the permission for sending\n";
      std::cout << "diagnostic information to Google, such as crash reports and usage\n";
      std::cout << "data from this Android Virtual Device, at any time by running\n";
      std::cout << "\"launch_cvd -report_anonymous_usage_stats=n\"\n";
      std::cout << "===================================================================\n\n";
    }
  } else {
    std::cout << "\n===================================================================\n\n";
  }
  for (;;) {
    switch (ch) {
      case 0:
      case '\r':
      case '\n':
      case 'y':
        return "y";
      case 'n':
        return "n";
      default:
        std::cout << "Must accept/reject anonymous usage statistics reporting (Y/n): ";
        FALLTHROUGH_INTENDED;
      case -1:
        std::cin.get(ch);
        // if there's no tty the EOF flag is set, in which case default to 'n'
        if (std::cin.eof()) {
          ch = 'n';
          std::cout << "n\n";  // for consistency with user input
        }
        ch = tolower(ch);
    }
  }
  return "";
}

bool HostToolsUpdated() {
  if (cuttlefish::CuttlefishConfig::ConfigExists()) {
    auto config = cuttlefish::CuttlefishConfig::Get();
    if (config) {
      auto current_tools = cuttlefish::HostToolsCrc();
      auto last_tools = config->host_tools_version();
      return current_tools != last_tools;
    }
  }
  return true;
}

// Hash table for all bool flag names
// Used to find bool flag and convert "flag"/"noflag" to "--flag=value"
// This is the solution for vectorize bool flags in gFlags

std::unordered_set<std::string> kBoolFlags = {"guest_enforce_security",
                                              "use_random_serial",
                                              "use_allocd",
                                              "use_sdcard",
                                              "pause_in_bootloader",
                                              "daemon",
                                              "enable_minimal_mode",
                                              "enable_modem_simulator",
                                              "console",
                                              "enable_sandbox",
                                              "restart_subprocesses",
                                              "enable_gpu_udmabuf",
                                              "enable_gpu_angle",
                                              "enable_audio",
                                              "enable_vehicle_hal_grpc_server",
                                              "start_gnss_proxy",
                                              "enable_bootanimation",
                                              "record_screen",
                                              "protected_vm",
                                              "enable_kernel_log",
                                              "kgdb",
                                              "start_webrtc",
                                              "smt",
                                              "vhost_net"};

struct BooleanFlag {
  bool is_bool_flag;
  bool bool_flag_value;
  std::string name;
};
BooleanFlag IsBoolArg(const std::string& argument) {
  // Validate format
  // we only deal with special bool case: -flag, --flag, -noflag, --noflag
  // and convert to -flag=true, --flag=true, -flag=false, --flag=false
  // others not in this format just return false
  std::string_view name = argument;
  if (!android::base::ConsumePrefix(&name, "-")) {
    return {false, false, ""};
  }
  android::base::ConsumePrefix(&name, "-");
  std::size_t found = name.find('=');
  if (found != std::string::npos) {
    // found "=", --flag=value case, it doesn't need convert
    return {false, false, ""};
  }

  // Validate it is part of the set
  std::string result_name(name);
  std::string_view new_name = result_name;
  if (result_name.length() == 0) {
    return {false, false, ""};
  }
  if (kBoolFlags.find(result_name) != kBoolFlags.end()) {
    // matched -flag, --flag
    return {true, true, result_name};
  } else if (android::base::ConsumePrefix(&new_name, "no")) {
    // 2nd chance to check -noflag, --noflag
    result_name = new_name;
    if (kBoolFlags.find(result_name) != kBoolFlags.end()) {
      // matched -noflag, --noflag
      return {true, false, result_name};
    }
  }
  // return status
  return {false, false, ""};
}

std::string FormatBoolString(const std::string& name_str, bool value) {
  std::string new_flag = "--" + name_str;
  if (value) {
    new_flag += "=true";
  } else {
    new_flag += "=false";
  }
  return new_flag;
}

bool OverrideBoolArg(std::vector<std::string>& args) {
  bool overrided = false;
  for (int index = 0; index < args.size(); index++) {
    const std::string curr_arg = args[index];
    BooleanFlag value = IsBoolArg(curr_arg);
    if (value.is_bool_flag) {
      // Override the value
      args[index] = FormatBoolString(value.name, value.bool_flag_value);
      overrided = true;
    }
  }
  return overrided;
}

class PerfettoConsumer : public perfetto::Consumer {
 public:
  void OnConnect() override { LOG(ERROR) << __PRETTY_FUNCTION__; }
  void OnDisconnect() override { LOG(ERROR) << __PRETTY_FUNCTION__; }
  void OnTracingDisabled(const std::string&) override {
    LOG(ERROR) << __PRETTY_FUNCTION__;
  }
  void OnTraceData(std::vector<perfetto::TracePacket> data,
                   bool more) override {
    LOG(ERROR) << __PRETTY_FUNCTION__ << "/" << data.size() << "/" << more;
  }
  void OnDetach(bool) override { LOG(ERROR) << __PRETTY_FUNCTION__; }
  void OnAttach(bool, const perfetto::TraceConfig&) override {
    LOG(ERROR) << __PRETTY_FUNCTION__;
  }
  void OnTraceStats(bool, const perfetto::TraceStats&) override {
    LOG(ERROR) << __PRETTY_FUNCTION__;
  }
  void OnObservableEvents(const perfetto::ObservableEvents&) override {
    LOG(ERROR) << __PRETTY_FUNCTION__;
  }
  void OnSessionCloned(const OnSessionClonedArgs&) override {
    LOG(ERROR) << __PRETTY_FUNCTION__;
  }
};

} // namespace

int main(int argc, char** argv) {
  ::android::base::InitLogging(argv, android::base::StderrLogger);

  FlagForwarder forwarder({kAssemblerBin, kRunnerBin});

  // Used to find bool flag and convert "flag"/"noflag" to "--flag=value"
  // This is the solution for vectorize bool flags in gFlags
  std::vector<std::string> args(argv + 1, argv + argc);
  if (OverrideBoolArg(args)) {
    for (int i = 1; i < argc; i++) {
      argv[i] = &args[i-1][0]; // args[] start from 0
    }
  }

  gflags::ParseCommandLineNonHelpFlags(&argc, &argv, false);

  if (FLAGS_share_sched_core) {
    ShareSchedCore();
  }

  std::vector<std::string> trace_opts = android::base::Split(FLAGS_trace, ",");
  std::unique_ptr<PerfettoConsumer> perfetto_consumer;
  std::thread task_runner_thread;
  std::unique_ptr<perfetto::base::UnixTaskRunner> perfetto_task_runner;
  std::unique_ptr<perfetto::TracingService::ConsumerEndpoint> perfetto_endpoint;
  std::unique_ptr<cuttlefish::Subprocess> traced;
  std::unique_ptr<cuttlefish::Subprocess> traced_probes;
  if (cuttlefish::Contains(trace_opts, "host")) {
    traced = std::make_unique<cuttlefish::Subprocess>(
        cuttlefish::Command(cuttlefish::HostBinaryPath("traced")).Start());

    cuttlefish::WaitForUnixSocket("/tmp/perfetto-consumer", 5);
    cuttlefish::WaitForUnixSocket("/tmp/perfetto-producer", 5);

    if (cuttlefish::Contains(trace_opts, "mount")) {
      mount("tracefs", "/sys/kernel/tracing", "tracefs", 0, nullptr);
    }

    if (cuttlefish::Contains(trace_opts, "sudo")) {
      cuttlefish::Command traced_probes_cmd("/usr/bin/sudo");
      traced_probes_cmd.AddParameter(
          cuttlefish::HostBinaryPath("traced_probes"));
      traced_probes =
          std::make_unique<cuttlefish::Subprocess>(traced_probes_cmd.Start());
    } else {
      cuttlefish::Command traced_probes_cmd(
          cuttlefish::HostBinaryPath("traced_probes"));
      traced_probes =
          std::make_unique<cuttlefish::Subprocess>(traced_probes_cmd.Start());
    }

    perfetto_consumer.reset(new PerfettoConsumer());
    perfetto_task_runner.reset(new perfetto::base::UnixTaskRunner());
    perfetto_endpoint = perfetto::ConsumerIPCClient::Connect(
        "/tmp/perfetto-consumer", perfetto_consumer.get(),
        perfetto_task_runner.get());
    CHECK(perfetto_endpoint.get())
        << "perfetto::ConsumerIPCClient::Connect failed";
    task_runner_thread =
        std::thread([&perfetto_task_runner]() { perfetto_task_runner->Run(); });

    perfetto::TracingInitArgs args;
    // args.backends |= perfetto::kInProcessBackend;
    args.backends |= perfetto::kSystemBackend;
    perfetto::Tracing::Initialize(args);
    perfetto::TrackEvent::Register();
    // perfetto::ConsoleInterceptor::Register();
    // perfetto::SysStatsDataSource::Register();

    // track_event_cfg.add_enabled_categories("cf");
    perfetto::TraceConfig cfg;
    cfg.set_write_into_file(true);
    cfg.set_file_write_period_ms(100);
    // cfg.set_output_path("/usr/local/google/home/schuffelen/cf.perfetto-trace");
    cfg.add_buffers()->set_size_kb(102400);  // Record up to 100 MiB.
    auto* ds_cfg = cfg.add_data_sources()->mutable_config();
    ds_cfg->set_name("track_event");
    auto* cpu_config = cfg.add_data_sources()->mutable_config();
    cpu_config->set_name("linux.sys_stats");
    perfetto::protos::gen::SysStatsConfig sys_cfg;
    sys_cfg.set_vmstat_period_ms(10);
    cpu_config->set_sys_stats_config_raw(sys_cfg.SerializeAsString());

    auto* ftrace_config = cfg.add_data_sources()->mutable_config();
    ftrace_config->set_name("linux.ftrace");
    perfetto::protos::gen::FtraceConfig inner_ftrace_config;
    inner_ftrace_config.add_ftrace_events("sched/sched_switch");
    inner_ftrace_config.add_ftrace_events("power/suspend_resume");
    inner_ftrace_config.add_ftrace_events("sched/sched_wakeup");
    inner_ftrace_config.add_ftrace_events("sched/sched_wakeup_new");
    inner_ftrace_config.add_ftrace_events("sched/sched_waking");
    inner_ftrace_config.add_ftrace_events("sched/sched_process_exit");
    inner_ftrace_config.add_ftrace_events("sched/sched_process_free");
    inner_ftrace_config.add_ftrace_events("task/task_newtask");
    inner_ftrace_config.add_ftrace_events("task/task_rename");
    inner_ftrace_config.add_ftrace_events("kvm/kvm_entry");
    inner_ftrace_config.add_ftrace_events("kvm/kvm_exit");
    inner_ftrace_config.add_ftrace_events("kvm/kvm_guest_fault");
    ftrace_config->set_ftrace_config_raw(
        inner_ftrace_config.SerializeAsString());

    // ds_cfg->mutable_interceptor_config()->set_name("console");
    perfetto::base::ScopedFile fd(
        open("cf.perfetto-trace", O_CREAT | O_TRUNC | O_RDWR, 0644));
    CHECK(fd.get() > -1) << "Failed to open output file: " << strerror(errno);
    perfetto_endpoint->EnableTracing(cfg, std::move(fd));

    perfetto::ProcessTrack process_track = perfetto::ProcessTrack::Current();
    perfetto::protos::gen::TrackDescriptor desc = process_track.Serialize();
    desc.mutable_process()->set_process_name("Example");
    perfetto::TrackEvent::SetTrackDescriptor(process_track, desc);
  }

  forwarder.UpdateFlagDefaults();

  gflags::HandleCommandLineHelpFlags();

  setenv("CF_CONSOLE_SEVERITY", FLAGS_verbosity.c_str(), /* replace */ false);
  setenv("CF_FILE_SEVERITY", FLAGS_file_verbosity.c_str(), /* replace */ false);

  auto use_metrics = FLAGS_report_anonymous_usage_stats;
  FLAGS_report_anonymous_usage_stats = ValidateMetricsConfirmation(use_metrics);

  if (FLAGS_track_host_tools_crc) {
    // TODO(b/159068082) Make decisions based on this value in assemble_cvd
    LOG(INFO) << "Host changed from last run: " << HostToolsUpdated();
  }

  cuttlefish::SharedFD assembler_stdout, assembler_stdout_capture;
  cuttlefish::SharedFD::Pipe(&assembler_stdout_capture, &assembler_stdout);

  cuttlefish::SharedFD launcher_report, assembler_stdin;
  bool should_generate_report = FLAGS_run_file_discovery;
  if (should_generate_report) {
    cuttlefish::SharedFD::Pipe(&assembler_stdin, &launcher_report);
  }

  auto instance_nums =
      cuttlefish::InstanceNumsCalculator().FromGlobalGflags().Calculate();
  if (!instance_nums.ok()) {
    LOG(ERROR) << instance_nums.error().Message();
    LOG(DEBUG) << instance_nums.error().Trace();
    abort();
  }

  if (cuttlefish::CuttlefishConfig::ConfigExists()) {
    auto previous_config = cuttlefish::CuttlefishConfig::Get();
    CHECK(previous_config);
    CHECK(!previous_config->Instances().empty());
    auto previous_instance = previous_config->Instances()[0];
    const auto& disks = previous_instance.virtual_disk_paths();
    auto overlay = previous_instance.PerInstancePath("overlay.img");
    auto used_overlay =
        std::find(disks.begin(), disks.end(), overlay) != disks.end();
    CHECK(used_overlay == FLAGS_use_overlay)
        << "Cannot transition between different values of --use_overlay "
        << "(Previous = " << used_overlay << ", current = " << FLAGS_use_overlay
        << "). To fix this, delete \"" << previous_config->root_dir()
        << "\" and any image files.";
  }

  CHECK(!instance_nums->empty()) << "Expected at least one instance";
  auto instance_num_str = std::to_string(*instance_nums->begin());
  setenv(cuttlefish::kCuttlefishInstanceEnvVarName, instance_num_str.c_str(),
         /* overwrite */ 1);

#if defined(__BIONIC__)
  // These environment variables are needed in case when Bionic is used.
  // b/171754977
  setenv("ANDROID_DATA", cuttlefish::DefaultHostArtifactsPath("").c_str(), /* overwrite */ 0);
  setenv("ANDROID_TZDATA_ROOT", cuttlefish::DefaultHostArtifactsPath("").c_str(), /* overwrite */ 0);
  setenv("ANDROID_ROOT", cuttlefish::DefaultHostArtifactsPath("").c_str(), /* overwrite */ 0);
#endif

  TRACE_EVENT_BEGIN("cf", "assemble_cvd");

  // SharedFDs are std::move-d in to avoid dangling references.
  // Removing the std::move will probably make run_cvd hang as its stdin never closes.
  auto assemble_proc =
      StartAssembler(std::move(assembler_stdin), std::move(assembler_stdout),
                     forwarder.ArgvForSubprocess(kAssemblerBin, args));

  if (should_generate_report) {
    WriteFiles(AvailableFilesReport(), std::move(launcher_report));
  }

  std::string assembler_output;
  if (cuttlefish::ReadAll(assembler_stdout_capture, &assembler_output) < 0) {
    int error_num = errno;
    LOG(ERROR) << "Read error getting output from assemble_cvd: " << strerror(error_num);
    return -1;
  }

  auto assemble_ret = assemble_proc.Wait();
  if (assemble_ret != 0) {
    LOG(ERROR) << "assemble_cvd returned " << assemble_ret;
    return assemble_ret;
  } else {
    LOG(DEBUG) << "assemble_cvd exited successfully.";
  }

  TRACE_EVENT_END("cf");

  std::atomic_bool run_cvd_failure = false;
  std::vector<std::thread> waiting_threads;
  for (const auto& instance_num : *instance_nums) {
    waiting_threads.emplace_back([instance_num, &assembler_output,
                                  &run_cvd_failure, &forwarder]() {
      TRACE_EVENT("cf", "run_cvd");
      cuttlefish::SharedFD runner_stdin_in, runner_stdin_out;
      cuttlefish::SharedFD::Pipe(&runner_stdin_out, &runner_stdin_in);
      std::string instance_num_str = std::to_string(instance_num);

      auto run_proc =
          StartRunner(std::move(runner_stdin_out),
                      forwarder.ArgvForSubprocess(kRunnerBin), instance_num);
      if (cuttlefish::WriteAll(runner_stdin_in, assembler_output) < 0) {
        int error_num = errno;
        LOG(ERROR) << "Could not write to run_cvd: " << strerror(error_num);
        run_cvd_failure = true;
        return;
      }
      runner_stdin_in->Close();
      auto run_ret = run_proc.Wait();
      if (run_ret != 0) {
        run_cvd_failure = true;
        LOG(ERROR) << "run_cvd returned " << run_ret;
      } else {
        LOG(DEBUG) << "run_cvd exited successfully.";
      }
    });
  }
  for (auto& thread : waiting_threads) {
    thread.join();
  }

  if (perfetto_endpoint) {
    perfetto_endpoint->DisableTracing();
  }
  if (perfetto_task_runner) {
    perfetto_task_runner->Quit();
    if (task_runner_thread.joinable()) {
      task_runner_thread.join();
    }
  }
  if (traced_probes) {
    traced_probes->Stop();
  }
  if (traced) {
    traced->Stop();
  }

  return run_cvd_failure ? -1 : 0;
}
