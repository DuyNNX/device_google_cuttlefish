#!/bin/bash
# Copyright 2023 Google Inc. All rights reserved.

# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at

#     http://www.apache.org/licenses/LICENSE-2.0

# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

# This script accepts 3 arguments:
# 1- Parent directory to store the artifacts
# 2- Build id for phone device
# 3- Build id for wear device
# If no arguments are passed, the script will use default values

# Enable strict error handling
set -euo pipefail

# Set default values for phone and wear build ids
default_phone_build_id="9481379"
default_wear_build_id="9481490"

# Define paths to directories and files
parent_dir=$(realpath "${1:-/tmp/artifacts}")
phone_dir="$parent_dir/phone"
wear_dir="$parent_dir/wear"
companion_apk="$parent_dir/companion.apk"

# Create parent directory if it doesn't exist
if [ ! -d "$parent_dir" ]; then
  echo "Parent directory $parent_dir not found, creating it now..."
  mkdir -p "$parent_dir"
  echo "Created parent directory $parent_dir"
else
  echo "Parent directory $parent_dir already exists"
fi

# Override default values if user passed arguments
phone_build_id="${2:-$default_phone_build_id}"
wear_build_id="${3:-$default_wear_build_id}"

# Create phone and wear directories if they don't exist
for dir in "$phone_dir" "$wear_dir"; do
  if [ ! -d "$dir" ]; then
    echo "Creating directory $dir..."
    mkdir -p "$dir"
  fi
done

# Fetch artifacts for phone device
cd "$phone_dir"
echo "Fetching artifacts for phone device with build id $phone_build_id..."
/google/data/ro/projects/android/fetch_artifact --bid "$phone_build_id" --target cf_x86_64_phone-userdebug "cf_x86_64_phone-img-$phone_build_id.zip" && /google/data/ro/projects/android/fetch_artifact --bid "$phone_build_id" --target cf_x86_64_phone-userdebug 'cvd-host_package.tar.gz'
unzip -qo "cf_x86_64_phone-img-$phone_build_id.zip"
tar -xzf cvd-host_package.tar.gz

echo "Launching CVD for phone device..."
HOME=$PWD bin/launch_cvd --dpi=240 --daemon --memory_mb=8196 --resume=false --cpus=4 --report_anonymous_usage_stats=yes

# Fetch artifacts for wear device
cd "$wear_dir"
echo "Fetching artifacts for wear device with build id $wear_build_id..."
/google/data/ro/projects/android/fetch_artifact --bid "$wear_build_id" --target cf_gwear_x86-userdebug "cf_gwear_x86-img-$wear_build_id.zip" && /google/data/ro/projects/android/fetch_artifact --bid "$wear_build_id" --target cf_gwear_x86-userdebug 'cvd-host_package.tar.gz'
unzip -qo "cf_gwear_x86-img-$wear_build_id.zip"
tar -xzf cvd-host_package.tar.gz

echo "Launching CVD for wear device..."
HOME=$PWD bin/launch_cvd \
--base_instance_num=2 \
--vhost_user_mac80211_hwsim="$phone_dir/cuttlefish_runtime.1/internal/vhost_user_mac80211" \
--rootcanal_instance_num=1 \
--daemon \
--cpus=4 \
--memory_mb=8196 \
--setupwizard_mode=REQUIRED \
--resume=false \
--report_anonymous_usage_stats=yes

cd "$parent_dir"
# Fetch companion app for wear device
echo "Fetching companion app for wear device..."
wget -qO "$companion_apk" "https://x20web.corp.google.com/users/el/ellisr/www/AndroidWear/companion_330690339_alldpi_minSdk26_releasekey_android_wear_denali_20230120_040556_RC03.apk"

echo "Done."
