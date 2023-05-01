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



# This script is accepts four arguments:
# --demo_path: Path to demo files
# --phone_build_id: Build ID for phone app
# --wear_build_id: Build ID for wear app
# --skip_fetch: Flag to skip fetching build artifacts
# if no arguments are passed, the script will use default values

# Enable strict error handling
set -euo pipefail

# Set default values for arguments
DEMO_PATH="/tmp/artifacts"
PHONE_BUILD_ID="9481379"
WEAR_BUILD_ID="9481490"
SKIP_FETCH=false

# Parse command line arguments
for ARGUMENT in "$@"
do
    # Split argument into key and value
    KEY=$(echo $ARGUMENT | cut -f1 -d=)
    VALUE=$(echo $ARGUMENT | cut -f2 -d=)

    # Check argument name and set variable
    #TODO: add help option
    case "$KEY" in
        "--demo_path")
            DEMO_PATH="$VALUE"
            ;;
        "--phone_build_id")
            PHONE_BUILD_ID="$VALUE"
            ;;
        "--wear_build_id")
            WEAR_BUILD_ID="$VALUE"
            ;;
        "--skip_fetch")
            SKIP_FETCH=true
            ;;
        *)
            # Handle unknown or unsupported options
            echo "ERROR: Unknown option '$KEY'"
            exit 1
            ;;
    esac
done

# Check that required arguments are present
if [ -z "$DEMO_PATH" ]; then
    echo "ERROR: Missing argument: --demo_path , use default path=/tmp/artifacts"
fi

if [ -z "$PHONE_BUILD_ID" ]; then
    echo "ERROR: Missing argument: --phone_build_id, use default build id"
fi

if [ -z "$WEAR_BUILD_ID" ]; then
    echo "ERROR: Missing argument: --wear_build_id, use default build id"
fi

# Use the arguments in your script as needed
echo "Launching demo with the following settings:"
echo "- Path to demo files: $DEMO_PATH"
echo "- Phone build ID: $PHONE_BUILD_ID"
echo "- Wear build ID: $WEAR_BUILD_ID"
echo "- Skip fetching artifacts: $SKIP_FETCH"


phone_dir="$DEMO_PATH/phone"
wear_dir="$DEMO_PATH/wear"
companion_apk="$DEMO_PATH/companion.apk"


# Create phone and wear directories if they don't exist
for dir in "$phone_dir" "$wear_dir"; do
  if [ ! -d "$dir" ]; then
    echo "Creating directory $dir..."
    mkdir -p "$dir"
  fi
done

# Fetch artifacts if SKIP_FETCH is disabled
if [ "$SKIP_FETCH" = true ] ; then
  echo "skip fetching artifacts"
else
  echo "fetch and extract artifacts"
  cd "$DEMO_PATH"

  # Fetch companion app for wear device
  echo "Fetching companion app for wear device..."
  wget -qO "$companion_apk" "https://x20web.corp.google.com/users/el/ellisr/www/AndroidWear/companion_330690339_alldpi_minSdk26_releasekey_android_wear_denali_20230120_040556_RC03.apk"

  # Fetch artifacts for phone device
  cd "$phone_dir"
  echo "Fetching artifacts for phone device with build id $PHONE_BUILD_ID..."
  /google/data/ro/projects/android/fetch_artifact --bid "$PHONE_BUILD_ID" --target cf_x86_64_phone-userdebug "cf_x86_64_phone-img-$PHONE_BUILD_ID.zip" && /google/data/ro/projects/android/fetch_artifact --bid "$PHONE_BUILD_ID" --target cf_x86_64_phone-userdebug 'cvd-host_package.tar.gz'
  unzip -qo "cf_x86_64_phone-img-$PHONE_BUILD_ID.zip"
  tar -xzf cvd-host_package.tar.gz

  # Fetch artifacts for wear device
  cd "$wear_dir"
  echo "Fetching artifacts for wear device with build id $WEAR_BUILD_ID..."
  /google/data/ro/projects/android/fetch_artifact --bid "$WEAR_BUILD_ID" --target cf_gwear_x86-userdebug "cf_gwear_x86-img-$WEAR_BUILD_ID.zip" && /google/data/ro/projects/android/fetch_artifact --bid "$WEAR_BUILD_ID" --target cf_gwear_x86-userdebug 'cvd-host_package.tar.gz'
  unzip -qo "cf_gwear_x86-img-$WEAR_BUILD_ID.zip"
  tar -xzf cvd-host_package.tar.gz
fi

echo "Launching CVD for phone device..."
cd "$phone_dir"
HOME=$PWD bin/launch_cvd --dpi=240 --daemon --memory_mb=8196 --resume=false --cpus=4 --report_anonymous_usage_stats=yes

echo "Launching CVD for wear device..."
cd "$wear_dir"
HOME=$PWD bin/launch_cvd \
--base_instance_num=2 \
--vhost_user_mac80211_hwsim="$phone_dir/cuttlefish_runtime.1/internal/vhost_user_mac80211" \
--rootcanal_attach_mode=true \
--daemon \
--cpus=4 \
--memory_mb=8196 \
--setupwizard_mode=REQUIRED \
--resume=false \
--report_anonymous_usage_stats=yes

echo "Done."