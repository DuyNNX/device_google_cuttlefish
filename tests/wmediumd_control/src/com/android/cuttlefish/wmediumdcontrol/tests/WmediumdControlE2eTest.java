/*
 * Copyright (C) 2022 The Android Open Source Project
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

import com.android.tradefed.device.ITestDevice;
import com.android.tradefed.device.TestDeviceOptions;
import com.android.tradefed.device.cloud.CommonLogRemoteFileUtil;
import com.android.tradefed.device.cloud.GceAvdInfo;
import com.android.tradefed.device.cloud.RemoteAndroidVirtualDevice;
import com.android.tradefed.device.cloud.RemoteSshUtil;
import com.android.tradefed.testtype.DeviceJUnit4ClassRunner;
import com.android.tradefed.testtype.junit4.BaseHostJUnit4Test;
import com.android.tradefed.log.LogUtil.CLog;
import com.android.tradefed.util.CommandResult;
import com.android.tradefed.util.CommandStatus;
import com.android.tradefed.util.IRunUtil;
import com.android.tradefed.util.RunUtil;

import java.io.BufferedReader;
import java.io.File;
import java.io.InputStreamReader;
import java.util.ArrayList;

import org.junit.Assert;
import org.junit.Before;
import org.junit.Test;
import org.junit.runner.RunWith;

@RunWith(DeviceJUnit4ClassRunner.class)
public class WmediumdControlE2eTest extends BaseHostJUnit4Test {
    String wmediumdControlCommand;

    ITestDevice testDevice;
    GceAvdInfo gceAvd;
    TestDeviceOptions options;
    IRunUtil runUtil;

    private static boolean isValidMacAddr(String str) {
        if (str.length() != 17) return false;
        for (int idx = 0; idx < 17; ++idx) {
            if (idx % 3 == 2) {
                if (str.charAt(idx) != ':') {
                    return false;
                }
            }
            else {
                if (Character.digit(str.charAt(idx), 16) == -1) {
                    return false;
                }
            }
        }
        return true;
    }

    private static String getInstanceHomePath(CommandResult acloudListCommandResult) {
        String[] parsedResult = acloudListCommandResult.getStdout().split("\n");
        for (String line : parsedResult) {
            if (line.contains("instance home:")) {
                String[] parsedLine = line.split(" ");
                return parsedLine[parsedLine.length - 1];
            }
        }
        return null;
    }

    private static ArrayList<String> getMacAddressList(CommandResult listStationsCommandResult) {
        ArrayList<String> macAddressList = new ArrayList<>();
        String[] parsedResult = listStationsCommandResult.getStdout().split(" |\t|\n");
        for (String chunk : parsedResult) {
            if (isValidMacAddr(chunk)) {
                macAddressList.add(chunk);
            }
        }
        return macAddressList;
    }

    private CommandResult runCommand(long timeout, String... command) {
        if (testDevice instanceof RemoteAndroidVirtualDevice) {
            return RemoteSshUtil.remoteSshCommandExec(gceAvd, options, runUtil, timeout, command);
        }
        else {
            return runUtil.runTimedCmd(timeout, command);
        }
    }

    @Before
    public void setUp() throws Exception {

        testDevice = getDevice();
        options = testDevice.getOptions();
        runUtil = new RunUtil();

        CLog.i("Test Device Class Name: " + testDevice.getClass().getSimpleName());
        if (testDevice instanceof RemoteAndroidVirtualDevice) {
            gceAvd = ((RemoteAndroidVirtualDevice) testDevice).getAvdInfo();
            //CommonLogRemoteFileUtil.fetchCommonFiles(null, gceAvd, options, runUtil);

            wmediumdControlCommand = "/home/vsoc-01/./bin/wmediumd_control --wmediumd_api_server=/home/vsoc-01/cuttlefish/instances/cvd-1/internal/wmediumd_api_server";
        }
        else {
            runUtil = new RunUtil();
            String configPath = System.getProperty("user.home") + "/cuttlefish/instances/cvd-1/cuttlefish_config.json";
            File file = new File(configPath);
            if (!file.exists()) {
                configPath = "/tmp/acloud_cvd_temp/local-instance-1/cuttlefish_runtime/instances/cvd-1/cuttlefish_config.json";
                file = new File(configPath);
                if (!file.exists()) {
                    configPath = "/home/vsoc-01/cuttlefish/instances/cvd-1/cuttlefish_config.json";
                    file = new File(configPath);
                    Assert.assertTrue(file.exists());
                }
            }
            runUtil.setEnvVariable("CUTTLEFISH_CONFIG_FILE", configPath);
            
            wmediumdControlCommand = getTestInformation().getDependencyFile("wmediumd_control", false).getAbsolutePath();
        }
    }

    @Test(timeout = 60 * 1000)
    public void testWmediumdControlListStations() throws Exception {
        if (!testDevice.connectToWifiNetwork("VirtWifi", "")) return;

        CommandResult listStationsCommandResult = runCommand(10000, wmediumdControlCommand, "list_stations");
        CLog.i(listStationsCommandResult.getStderr()); //////////////////////////////// TODO
        Assert.assertEquals(listStationsCommandResult.getStatus(), CommandStatus.SUCCESS);

        String[] lines = listStationsCommandResult.getStdout().split("\n");

        String[] parsedTotalStationsLine = lines[0].split(" ");
        Assert.assertEquals(lines.length - 3, Integer.parseInt(parsedTotalStationsLine[parsedTotalStationsLine.length-1]));

        for (int idx = 3; idx < lines.length; ++idx) {
            String[] parsedStationInfoLine = lines[idx].split("\t");
            Assert.assertTrue(isValidMacAddr(parsedStationInfoLine[0]));
            Double.parseDouble(parsedStationInfoLine[1]);
            Double.parseDouble(parsedStationInfoLine[2]);
            Integer.parseInt(parsedStationInfoLine[3]);
        }
    }
}
