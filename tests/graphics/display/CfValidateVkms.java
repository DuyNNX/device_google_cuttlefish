/*
 * Copyright (C) 2025 The Android Open Source Project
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

package com.android.cuttlefish.tests;

import static com.google.common.truth.Truth.assertThat;

import com.android.cuttlefish.tests.utils.CuttlefishHostTest;
import com.android.cuttlefish.tests.utils.UnlockScreenRule;
import com.android.tradefed.log.LogUtil.CLog;
import com.android.tradefed.testtype.DeviceJUnit4ClassRunner;
import com.android.tradefed.testtype.DeviceJUnit4ClassRunner.TestLogData;
import com.android.tradefed.testtype.junit4.BaseHostJUnit4Test;
import java.awt.Color;
import java.util.Arrays;
import java.util.List;
import org.junit.After;
import org.junit.Assert;
import org.junit.Before;
import org.junit.Rule;
import org.junit.Test;
import org.junit.rules.TestRule;
import org.junit.runner.RunWith;

/**
 * Tests that exercises Vkms on device. By using `setup_vkms_2_connectors` binary, test Vkms can is enabled and can spin up 2 connectors.
 */
@RunWith(DeviceJUnit4ClassRunner.class)
public class CfValidateVkms extends CuttlefishHostTest {
    @Rule public TestLogData mLogs = new TestLogData();

    private static final String TEST_BINARY = "setup_vkms_2_connectors";
    private static final String DEVICE_TEST_DIR =
        "/data/cf_display_tests/" + CfValidateVkms.class.getSimpleName();
    private static final String VKMS_DIR = "/config/vkms";
    private String mVkmsInstanceName = null;
    private Thread binaryRunThread;

    @Before
    public void setUp() throws Exception {
        getDevice().executeShellCommand(DEVICE_TEST_DIR + "/" + TEST_BINARY);
        
        // Find the VKMS instance name
        String output = getDevice().executeShellCommand("ls -1a " + VKMS_DIR);
        CLog.i("VKMS directory contents: %s", output);
        
        // Split output by newline and filter out "." and ".." entries
        List<String> entries = Arrays.stream(output.split("\\r?\\n"))
                .filter(entry -> !entry.equals(".") && !entry.equals("..") && !entry.isEmpty())
                .toList();
        
        // Verify there is exactly one entry (our VKMS instance)
        assertThat(entries).hasSize(1);
        
        // Save the VKMS instance name for future tests
        mVkmsInstanceName = entries.get(0);
        CLog.i("Found VKMS instance: %s", mVkmsInstanceName);
    }

    @After
    public void tearDown() throws Exception {
        // Skip cleanup if VKMS instance wasn't found
        if (mVkmsInstanceName == null) {
            CLog.w("No VKMS instance to clean up");
            return;
        }

        CLog.i("Disabling and cleaning up VKMS instance: %s", mVkmsInstanceName);
        
        // Disable the VKMS instance
        getDevice().executeShellCommand("echo 0 > " + VKMS_DIR + "/" + mVkmsInstanceName + "/enabled");
        
        // Complete cleanup according to documentation
        getDevice().executeShellCommand("rm /config/vkms/" + mVkmsInstanceName + "/planes/*/possible_crtcs/*");
        getDevice().executeShellCommand("rm /config/vkms/" + mVkmsInstanceName + "/encoders/*/possible_crtcs/*");
        getDevice().executeShellCommand("rm /config/vkms/" + mVkmsInstanceName + "/connectors/*/possible_encoders/*");
        getDevice().executeShellCommand("rmdir /config/vkms/" + mVkmsInstanceName + "/planes/*");
        getDevice().executeShellCommand("rmdir /config/vkms/" + mVkmsInstanceName + "/crtcs/*");
        getDevice().executeShellCommand("rmdir /config/vkms/" + mVkmsInstanceName + "/encoders/*");
        getDevice().executeShellCommand("rmdir /config/vkms/" + mVkmsInstanceName + "/connectors/*");
        getDevice().executeShellCommand("rmdir /config/vkms/" + mVkmsInstanceName);

        // Verify that the VKMS instance directory no longer exists
        String checkDirCmd = "[ ! -d " + VKMS_DIR + "/" + mVkmsInstanceName + " ] && echo 'does not exist'";
        assertThat(getDevice().executeShellCommand(checkDirCmd).trim()).isEqualTo("does not exist");
    }

    @Test
    public void testVkmsExists() throws Exception {
        assertThat(mVkmsInstanceName).isNotNull();
        
        // Verify the instance exists as a directory
        String checkDirCmd = "[ -d " + VKMS_DIR + "/" + mVkmsInstanceName + " ] && echo 'exists'";
        assertThat(getDevice().executeShellCommand(checkDirCmd).trim()).isEqualTo("exists");
    }

    @Test
    public void testVkmsIsHwcDevice() throws Exception {
        // Verify that VKMS is correctly set as the HWC DRM device
        String getPropertyCmd = "getprop vendor.hwc.drm.device";
        String devicePath = getDevice().executeShellCommand(getPropertyCmd).trim();
        
        // Check if the property exists and is set to the expected value
        assertThat(devicePath).isEqualTo("/dev/dri/card1");
        
        // Verify the device node exists
        String checkDeviceCmd = "[ -e " + devicePath + " ] && echo 'exists'";
        assertThat(getDevice().executeShellCommand(checkDeviceCmd).trim()).isEqualTo("exists");
        
        CLog.i("Confirmed VKMS is set as HWC device: %s", devicePath);
    }

    @Test
    public void testVkmsEnabled() throws Exception {
        // Verify the VKMS instance is enabled
        String checkEnabledCmd = "cat " + VKMS_DIR + "/" + mVkmsInstanceName + "/enabled";
        assertThat(getDevice().executeShellCommand(checkEnabledCmd).trim()).isEqualTo("1");
    }

    @Test
    public void testVkmsWith2Connectors() throws Exception {
        // Verify the VKMS instance has 2 connectors
        String checkConnectorsCmd = "ls -1 " + VKMS_DIR + "/" + mVkmsInstanceName + "/connectors | wc -l";
        assertThat(getDevice().executeShellCommand(checkConnectorsCmd).trim()).isEqualTo("2");
    }
}
