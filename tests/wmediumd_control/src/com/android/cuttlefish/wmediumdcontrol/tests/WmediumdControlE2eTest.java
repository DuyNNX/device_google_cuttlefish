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

    IRunUtil runUtil;
    String wmediumdControlPath;

    @Before
    public void setUp() throws Exception {
        runUtil = new RunUtil();

        wmediumdControlPath = getTestInformation().getDependencyFile("wmediumd_control", false).getAbsolutePath();
        CLog.i("Wmediumd Control Binary Path: " + wmediumdControlPath);

        // Set up cuttlefish config file path
        CommandResult acloudListCommandResult = runUtil.runTimedCmd(10000, "acloud", "list", "-vv");
        Assert.assertEquals(acloudListCommandResult.getStatus(), CommandStatus.SUCCESS);
        String instanceHomePath = getWmediumdApiServerPath(acloudListCommandResult.getStdout());
        runUtil.setEnvVariable("CUTTLEFISH_CONFIG_FILE", instanceHomePath + "/cuttlefish_config.json");
    }


    private String runWmediumdControlCommand(String subcommand) throws Exception {
        CommandResult result = runUtil.runTimedCmd(1000, wmediumdControlPath, subcommand);
        return result.getStdout();
    }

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

    private static String getWmediumdApiServerPath(String acloudListCommandResult) {
        String[] parsedResult = acloudListCommandResult.split("\n");
        for (String line : parsedResult) {
            if (line.contains("instance home:")) {
                String[] parsedLine = line.split(" ");
                return parsedLine[parsedLine.length - 1];
            }
        }
        return null;
    }

    private static ArrayList<String> getMacAddressList(String listStationsCommandResult) {
        ArrayList<String> macAddressList = new ArrayList<>();

        String[] parsedResult = listStationsCommandResult.split(" |\t|\n");
        for (String chunk : parsedResult) {
            if (isValidMacAddr(chunk)) {
                macAddressList.add(chunk);
            }
        }
        return macAddressList;
    }

    // private static int getRSSI(String wifiScanCommandResult) {
    //     String[] parsedResult = wifiScanCommandResult.split(",");
    //     for (String chunk : parsedResult) {
    //         if (chunk.contains("RSSI:")) {
    //             String[] parsedChunk = chunk.trim().split(" ");
    //             Assert.assertEquals(parsedChunk.length, 2);
    //             return Integer.parseInt(parsedChunk[1]);
    //         }
    //     }
    //     return 0;
    // }

    private static String runCommand(String command) {
        try {
            Process process = Runtime.getRuntime().exec(command);
            process.waitFor();
            BufferedReader reader = new BufferedReader(new InputStreamReader(process.getInputStream()));

            StringBuffer buffer = new StringBuffer();
            String line;
            while ((line = reader.readLine()) != null) {
                buffer.append(line);
                buffer.append("\n");
            }

            return buffer.toString();
        } catch (Exception ex) {
            return null;
        }
    }


    @Test(timeout = 60 * 1000)
    public void testWmediumdControlListStations() throws Exception {
        if (!getDevice().connectToWifiNetwork("VirtWifi", "")) return;

        String listStationsCommandResult = runWmediumdControlCommand("list_stations");

        String[] lines = listStationsCommandResult.split("\n");

        String[] parsedTotalStationsLine = lines[0].split(" ");
        Assert.assertEquals(lines.length - 3, Integer.parseInt(parsedTotalStationsLine[parsedTotalStationsLine.length-1]));

        for (int idx = 3; idx < lines.length; ++idx) {
            String[] parsedStationInfoLine = lines[idx].split("\t");
            Assert.assertTrue(isValidMacAddr(parsedStationInfoLine[0]));
            double x = Double.parseDouble(parsedStationInfoLine[1]);
            double y = Double.parseDouble(parsedStationInfoLine[2]);
            int tx_power = Integer.parseInt(parsedStationInfoLine[3]);
        }
    }

    // @Test(timeout = 60 * 1000)
    // public void testWmediumdControlSetSnr() throws Exception {
    //     if (!getDevice().connectToWifiNetwork("VirtWifi", "")) return;

    //     String listStationsCommandResult = runCommand("wmediumd_control list_stations");
    //     ArrayList<String> macAddressList = getMacAddressList(listStationsCommandResult);
    //     Assert.assertTrue(macAddressList.size() >= 2);

    //     String wifiScanCommandResult;

    //     runCommand("wmediumd_control set_snr " + macAddressList.get(0) + " " + macAddressList.get(1) + " 10");
    //     Thread.sleep(10000);
    //     wifiScanCommandResult = runCommand("adb shell cmd wifi status");
    //     int rssiSnr10 = getRSSI(wifiScanCommandResult);

    //     runCommand("wmediumd_control set_snr " + macAddressList.get(0) + " " + macAddressList.get(1) + " 90");
    //     Thread.sleep(10000);
    //     wifiScanCommandResult = runCommand("adb shell cmd wifi status");
    //     int rssiSnr90 = getRSSI(wifiScanCommandResult);

    //     Assert.assertTrue(rssiSnr10 < rssiSnr90);
    // }

    // @Test(timeout = 60 * 1000)
    // public void testWmediumdControlSetPosition() throws Exception {
    //     if (!getDevice().connectToWifiNetwork("VirtWifi", "")) return;

    //     String listStationsCommandResult = runCommand("wmediumd_control list_stations");
    //     ArrayList<String> macAddressList = getMacAddressList(listStationsCommandResult);
    //     Assert.assertEquals(macAddressList.size(), 2);

    //     runCommand("wmediumd_control set_position " + macAddressList.get(0) + " 0.0 0.0");

    //     String wifiScanCommandResult;

    //     runCommand("wmediumd_control set_position " + macAddressList.get(1) + " 0.0 1000.0");
    //     Thread.sleep(10000);
    //     wifiScanCommandResult = runCommand("adb shell cmd wifi status");
    //     int rssiDistance1000 = getRSSI(wifiScanCommandResult);

    //     runCommand("wmediumd_control set_position " + macAddressList.get(1) + " 100.0 0.0");
    //     Thread.sleep(10000);
    //     wifiScanCommandResult = runCommand("adb shell cmd wifi status");
    //     int rssiDistance100 = getRSSI(wifiScanCommandResult);

    //     runCommand("wmediumd_control set_position " + macAddressList.get(1) + " 0.0 10.0");
    //     Thread.sleep(10000);
    //     wifiScanCommandResult = runCommand("adb shell cmd wifi status");
    //     int rssiDistance10 = getRSSI(wifiScanCommandResult);

    //     Assert.assertTrue(rssiDistance1000 < rssiDistance100);
    //     Assert.assertTrue(rssiDistance100 < rssiDistance10);
    // }
}
