/*
 * Copyright (C) 2021 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#pragma once

#include <string>
#include <vector>

#include "host/libs/vm_manager/vm_manager.h"

#include "common/libs/fs/shared_fd.h"

namespace cuttlefish {
namespace vm_manager {

// Starts a guest VM using the gem5 command directly. It requires the host
// package to support the gem5 capability.
class Gem5Manager : public VmManager {
 public:
  static std::string name() { return "gem5"; }

  Gem5Manager(Arch);
  virtual ~Gem5Manager() = default;

  bool IsSupported() override;
  std::vector<std::string> ConfigureGraphics(
      const CuttlefishConfig& config) override;
  std::string ConfigureBootDevices(int num_disks) override;

  std::vector<cuttlefish::Command> StartCommands(
      const CuttlefishConfig& config) override;

 private:
  Arch arch_;
};

const std::string starter_fs = R"CPP_STR_END(import os
import m5
from m5.util import addToPath
from m5.objects import *
from m5.options import *
import argparse

m5.util.addToPath('../..')

from common import SysPaths
from common import ObjectList
from common import MemConfig
from common.cores.arm import HPI

import devices


default_kernel = 'vmlinux.arm64'
default_disk = 'linaro-minimal-aarch64.img'

cpu_types = {

    "atomic" : ( AtomicSimpleCPU, None, None, None, None),
    "minor" : (MinorCPU,
               devices.L1I, devices.L1D,
               devices.WalkCache,
               devices.L2),
    "hpi" : ( HPI.HPI,
              HPI.HPI_ICache, HPI.HPI_DCache,
              HPI.HPI_WalkCache,
              HPI.HPI_L2)
}

def create_cow_image(name):
    image = CowDiskImage()
    image.child.image_file = SysPaths.disk(name)

    return image;


def create(args):
    if args.script and not os.path.isfile(args.script):
        print("Error: Bootscript %s does not exist" % args.script)
        sys.exit(1)

    cpu_class = cpu_types[args.cpu][0]
    mem_mode = cpu_class.memory_mode()
    want_caches = True if mem_mode == "timing" else False

    system = devices.SimpleSystem(want_caches,
                                  args.mem_size,
                                  mem_mode=mem_mode,
                                  workload=ArmFsLinux(
                                      object_file=
                                      SysPaths.binary(args.kernel)),
                                  readfile=args.script)

    MemConfig.config_mem(args, system)

    pci_devices = []

    device = PciVirtIO(vio=VirtIOConsole(device=Terminal(number=0)))
    pci_devices.append(device)

    device = PciVirtIO(vio=VirtIOConsole(device=Terminal(number=1,
                                                         outfile="none")))
    pci_devices.append(device)

    device = PciVirtIO(vio=VirtIOConsole(device=Terminal(number=2)))
    pci_devices.append(device)

    device = PciVirtIO(vio=VirtIOConsole(device=Terminal(number=3,
                                                         outfile="none")))
    pci_devices.append(device)

    device = PciVirtIO(vio=VirtIOConsole(device=Terminal(number=4,
                                                         outfile="none")))
    pci_devices.append(device)

    device = PciVirtIO(vio=VirtIOConsole(device=Terminal(number=5,
                                                         outfile="none")))
    pci_devices.append(device)

    device = PciVirtIO(vio=VirtIOConsole(device=Terminal(number=6,
                                                         outfile="none")))
    pci_devices.append(device)

    for disk in args.disk_image:
        device = PciVirtIO(vio=VirtIOBlock(image=create_cow_image(disk)))
        pci_devices.append(device)

    system.pci_devices = pci_devices

    for dev in system.pci_devices:
        system.attach_pci(dev)

    system.connect()

    system.cpu_cluster = [
        devices.CpuCluster(system,
                           args.num_cores,
                           args.cpu_freq, "1.0V",
                           *cpu_types[args.cpu]),
    ]

    system.addCaches(want_caches, last_cache_level=2)

    system.realview.setupBootLoader(system, SysPaths.binary)

    if args.dtb:
        system.workload.dtb_filename = args.dtb
    else:
        system.workload.dtb_filename = \
            os.path.join(m5.options.outdir, 'system.dtb')
        system.generateDtb(system.workload.dtb_filename)

    if args.initrd:
        system.workload.initrd_filename = args.initrd

    kernel_cmd = [
        "lpj=19988480",
        "norandmaps",
        "mem=%s" % args.mem_size,
        "console=hvc0",
        # Reboot immediately on panic
        "panic=-1",
        # Earlycon debug support
        "earlycon=pl011,mmio32,0x1c090000",
        # Print verbose audit/avc messages
        "audit=1",
        # Enable unlimited logging from userspace
        "printk.devkmsg=on",
        # Custom firmware load path
        "firmware_class.path=/vendor/etc/",
        # Enable kfence with 500ms interval
        "kfence.sample_interval=500",
        # Enable partitioned loop devices
        "loop.max_part=7",
        # Enable bootconfig parsing
        "bootconfig",
    ]
    system.workload.command_line = " ".join(kernel_cmd)

    return system


def run(args):
    cptdir = m5.options.outdir
    if args.checkpoint:
        print("Checkpoint directory: %s" % cptdir)

    while True:
        event = m5.simulate()
        exit_msg = event.getCause()
        if exit_msg == "checkpoint":
            print("Dropping checkpoint at tick %d" % m5.curTick())
            cpt_dir = os.path.join(m5.options.outdir, "cpt.%d" % m5.curTick())
            m5.checkpoint(os.path.join(cpt_dir))
            print("Checkpoint done.")
        else:
            print(exit_msg, " @ ", m5.curTick())
            break

    sys.exit(event.getCode())


def main():
    parser = argparse.ArgumentParser(epilog=__doc__)

    parser.add_argument("--dtb", type=str, default=None,
                        help="DTB file to load")
    parser.add_argument("--kernel", type=str, default=default_kernel,
                        help="Linux kernel")
    parser.add_argument("--initrd", type=str, default=None,
                        help="initrd/initramfs file to load")
    parser.add_argument("--disk-image", action="append", type=str,
                        default=[],
                        help="Disks to instantiate")
    parser.add_argument("--script", type=str, default="",
                        help = "Linux bootscript")
    parser.add_argument("--cpu", type=str, choices=list(cpu_types.keys()),
                        default="atomic",
                        help="CPU model to use")
    parser.add_argument("--cpu-freq", type=str, default="4GHz")
    parser.add_argument("--num-cores", type=int, default=1,
                        help="Number of CPU cores")
    parser.add_argument("--mem-type", default="DDR3_1600_8x8",
                        choices=ObjectList.mem_list.get_names(),
                        help = "type of memory to use")
    parser.add_argument("--mem-channels", type=int, default=1,
                        help = "number of memory channels")
    parser.add_argument("--mem-ranks", type=int, default=None,
                        help = "number of memory ranks per channel")
    parser.add_argument("--mem-size", action="store", type=str,
                        default="2GB",
                        help="Specify the physical memory size")
    parser.add_argument("--checkpoint", action="store_true")
    parser.add_argument("--restore", type=str, default=None)


    args = parser.parse_args()

    root = Root(full_system=True)
    root.system = create(args)

    if args.restore is not None:
        m5.instantiate(args.restore)
    else:
        m5.instantiate()

    run(args)


if __name__ == "__m5_main__":
    main()
)CPP_STR_END";

} // namespace vm_manager
} // namespace cuttlefish
