# Cuttlefish Getting Started

## Try Cuttlefish

1. Make sure virtualization with KVM is available.

   ```bash
   grep -c -w "vmx\|svm" /proc/cpuinfo
   ```

   This should return a non-zero value. If running on a cloud machine, this may
   take cloud-vendor-specific steps to enable. For Google Compute Engine
   specifically, see the [GCE guide].

  [GCE guide]: https://cloud.google.com/compute/docs/instances/enable-nested-virtualization-vm-instances

*** promo
   ARM specific steps:
   - When running on an ARM machine, the most direct way is to check
   for the existence of `/dev/kvm`. Note that this method can also be used to
   confirm support of KVM on any environment.
   - Before proceeding to the next step, please first follow
   [the guide](multiarch-howto.md) to adjust APT sources.
***

2. Download, build, and install the host debian package:

   ```bash
   sudo apt install -y git devscripts config-package-dev debhelper-compat golang
   git clone https://github.com/google/android-cuttlefish
   cd android-cuttlefish
   debuild -i -us -uc -b -d
   sudo dpkg -i ../cuttlefish-common_*_*64.deb || sudo apt-get install -f
   sudo usermod -aG kvm,cvdnetwork,render $USER
   sudo reboot
   ```

   The reboot will trigger installing additional kernel modules and applying
   udev rules.

3. Go to http://ci.android.com/
4. Enter a branch name. Start with `aosp-master` if you don't know what you're
   looking for
5. Navigate to `aosp_cf_x86_64_phone` and click on `userdebug` for the latest build

*** promo
   For ARM, use branch `aosp-master-throttled-copped` and device target `aosp_cf_arm64_only_phone-userdebug`
***

6. Click on `Artifacts`
7. Scroll down to the OTA images. These packages look like
   `aosp_cf_x86_64_phone-img-xxxxxx.zip` -- it will always have `img` in the name.
   Download this file
8. Scroll down to `cvd-host_package.tar.gz`. You should always download a host
   package from the same build as your images.
9. On your local system, combine the packages:

   ```bash
   mkdir cf
   cd cf
   tar xvf /path/to/cvd-host_package.tar.gz
   unzip /path/to/aosp_cf_x86_64_phone-img-xxxxxx.zip
   ```

10. Launch cuttlefish with:

   `$ HOME=$PWD ./bin/launch_cvd`

## Debug Cuttlefish

You can use `adb` to debug it, just like a physical device:

   `$ ./bin/adb -e shell`

## Launch Viewer (WebRTC)

When launching with `---start_webrtc` (the default), you can see a list of all
available devices at `https://localhost:8443` . For more information, see the
WebRTC on Cuttlefish
[documentation](https://source.android.com/setup/create/cuttlefish-ref-webrtc).

## Stop Cuttlefish

You will need to stop the virtual device within the same directory as you used
to launch the device.

    `$ HOME=$PWD ./bin/stop_cvd`

## Test Connectivity of Multiple Device

Running multiple Cuttlefish can be simply done by executing following command

    `$ HOME=$PWD ./bin/launch_cvd --num_instances=2`

When you are running two or more instances using `--num_instances=n` flag,
instances share medium for WiFi and Bluetooth. So, Cuttlefish instance can
discover / connect other devices via Bluetooth / WiFi without any other action.

But, If you are executing multiple instances by using flag `--base_instance_num=n`
and multiple `launch_cvd` command, you need to specify wmediumd's vhost server
path to share WiFi medium, and also need to prevent launching AP vm images.

Example)

Launching 2 Cuttlefish instances that shares WiFi medium using serial execution
of launch_cvd

```bash
$ launch_cvd
```

```bash
$ launch_cvd --base_instance_num=2 \
    --vhost_user_mac80211_hwsim=$HOME/cuttlefish_runtime.1/internal/vhost_user_mac80211 \
    --ap_kernel_image="" --ap_rootfs_image=""
```

### Bluetooth

Bluetooth of Cuttlefish can be controlled with the Web UI command line console.

At console, it has several commands to control bluetooth

* list - List current devices and phys
* add DEVICE_TYPE [ARGS] - Create new device of type DEVICE_TYPE
  * Device type and args
    * `beacon [MAC_ADDRESS] [ADVERTISE_INTERVAL]`
    * `scripted_beacon [MAC_ADDRESS] [CONFIG_PATH] [EVENTS_PATH]`
    * `keyboard [MAC_ADDRESS] [ADVERTISE_INTERVAL]`
    * `loopback [MAC_ADDRESS] [ADVERTISE_INTERVAL]`
    * `sniffer`
* del DEVICE_INDEX - Delete a device
* add_phy PHY_TYPE - Add new phy with PHY_TYPE
* del_phy PHY_INDEX - Delete a phy
* add_device_to_phy DEVICE_INDEX PHY_INDEX - Add a device to phy
* del_device_from_phy DEVICE_INDEX PHY_INDEX - Delete a device from phy
* add_remote HOSTNAME PORT PHY_TYPE - Add a remote Rootcanal as device and
register it to phy

### WiFi

`wmediumd_control` is a WiFi medium control command line program. It has
commands to manipulate WiFi.
* set_snr MAC_ADDR1 MAC_ADDR2 SNR_VALUE

  `Set SNR value (0~255) between two station`
* start_pcap PCAP_FILE_PATH

  `Start capturing all frames transmitted to air and stores it to .pcap file`

* stop_pcap

  `Stop and finalize current packet capture`
* list_stations

  `List all stations attached to wmediumd`
