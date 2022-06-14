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

import java.io.BufferedReader;
import java.io.InputStreamReader;
import java.util.ArrayList;

import org.junit.Assert;
import org.junit.Before;
import org.junit.Test;
import org.junit.runner.RunWith;

@RunWith(DeviceJUnit4ClassRunner.class)
public class WmediumdControlE2eTest extends BaseHostJUnit4Test {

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

    private static int getRSSI(String wifiScanCommandResult) {
        String[] parsedResult = wifiScanCommandResult.split(",");
        for (String chunk : parsedResult) {
            if (chunk.contains("RSSI:")) {
                String[] parsedChunk = chunk.trim().split(" ");
                Assert.assertEquals(parsedChunk.length, 2);
                return Integer.parseInt(parsedChunk[1]);
            }
        }
        return 0;
    }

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
    public void testWmediumdControlSetPosition() throws Exception {
        if (!getDevice().connectToWifiNetwork("VirtWifi", "")) return;

        String listStationsCommandResult = runCommand("wmediumd_control list_stations");
        ArrayList<String> macAddressList = getMacAddressList(listStationsCommandResult);
        Assert.assertEquals(macAddressList.size(), 2);

        runCommand("wmediumd_control set_position " + macAddressList.get(0) + " 0.0 0.0");

        String wifiScanCommandResult;
   
        runCommand("wmediumd_control set_position " + macAddressList.get(1) + " 0.0 1000.0");
        Thread.sleep(10000);
        wifiScanCommandResult = runCommand("adb shell cmd wifi status");
        int rssiDistance1000 = getRSSI(wifiScanCommandResult);

        runCommand("wmediumd_control set_position " + macAddressList.get(1) + " 100.0 0.0");
        Thread.sleep(10000);
        wifiScanCommandResult = runCommand("adb shell cmd wifi status");
        int rssiDistance100 = getRSSI(wifiScanCommandResult);

        runCommand("wmediumd_control set_position " + macAddressList.get(1) + " 0.0 10.0");
        Thread.sleep(10000);
        wifiScanCommandResult = runCommand("adb shell cmd wifi status");
        int rssiDistance10 = getRSSI(wifiScanCommandResult);

        runCommand("wmediumd_control set_position " + macAddressList.get(1) + " 0.0 0.0");
        Thread.sleep(10000);
        wifiScanCommandResult = runCommand("adb shell cmd wifi status");
        int rssiDistance0 = getRSSI(wifiScanCommandResult);

        Assert.assertTrue(rssiDistance1000 < rssiDistance100);
        Assert.assertTrue(rssiDistance100 < rssiDistance10);
        Assert.assertTrue(rssiDistance10 < rssiDistance0);
    }
}