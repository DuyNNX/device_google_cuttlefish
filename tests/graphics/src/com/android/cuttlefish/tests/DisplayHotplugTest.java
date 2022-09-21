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

import static com.google.common.truth.Truth.assertThat;

import com.android.tradefed.device.DeviceNotAvailableException;
import com.android.tradefed.log.LogUtil.CLog;
import com.android.tradefed.testtype.DeviceJUnit4ClassRunner;
import com.android.tradefed.testtype.junit4.BaseHostJUnit4Test;
import com.android.tradefed.util.CommandResult;
import com.android.tradefed.util.CommandStatus;
import com.google.common.base.Strings;

import java.io.BufferedReader;
import java.io.InputStreamReader;
import java.util.ArrayList;
import java.util.List;

import org.junit.Assert;
import org.junit.Test;
import org.junit.runner.RunWith;
import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

/**
 * Tests that a Cuttlefish device can interactively connect and disconnect displays.
 */
@RunWith(DeviceJUnit4ClassRunner.class)
public class DisplayHotplugTest extends BaseHostJUnit4Test {

    private CommandResult runHostCommand(String command) {
        String[] commandParts = command.split(" ");
        CLog.i("Running command: %s", command);

        try {
            ProcessBuilder processBuilder = new ProcessBuilder(commandParts);
            Process process = processBuilder.start();

            StringBuilder output = new StringBuilder();
            BufferedReader outputReader = new BufferedReader(
                new InputStreamReader(process.getInputStream()));

            String s;
            while ((s = outputReader.readLine()) != null) {
                output.append(s);
            }

            CommandResult commandResult = new CommandResult();
            commandResult.setStdout(output.toString());
            if (process.waitFor() == 0) {
                commandResult.setStatus(CommandStatus.SUCCESS);
            } else {
                commandResult.setStatus(CommandStatus.FAILED);
            }
            return commandResult;
        } catch (Exception e) {
            e.printStackTrace();
            CLog.e("command failed: %s", e);
            return null;
        }
    }

    public class DisplayInfo {
        public int width;
        public int height;

        public DisplayInfo(int width, int height) {
            this.width = width;
            this.height = height;
        }

        @Override
        public boolean equals(Object obj) {
            if (obj == null) {
                return false;
            }
            if (obj.getClass() != this.getClass()) {
                return false;
            }

            final DisplayInfo other = (DisplayInfo) obj;
            return this.width == other.width && this.height == other.height;
        }
    }

    private List<DisplayInfo> parseDisplayInfos(String data) {
        if (Strings.isNullOrEmpty(data)) {
            CLog.w("Failed to parse display info: null input string.");
            return null;
        }
        JSONObject json;
        try {
            json = new JSONObject(data);
        } catch (JSONException e) {
            CLog.w("Failed to parse display info JSON from: %s", data);
            return null;
        }

        List<DisplayInfo> displayInfos = new ArrayList<DisplayInfo>();

        try {
            JSONArray jsonDisplays = json.getJSONArray("displays");
            for (int i = 0; i < jsonDisplays.length(); i++) {
                JSONObject jsonDisplay = jsonDisplays.getJSONObject(i);
                int w = jsonDisplay.getInt("width");
                int h = jsonDisplay.getInt("height");
                displayInfos.add(new DisplayInfo(w, h));
            }
        } catch (JSONException e) {
            CLog.w("Failed to extract display info from JSON: %s", data);
            return null;
        }

        return displayInfos;
    }

    public List<DisplayInfo> getDisplays() throws DeviceNotAvailableException {
        getDevice();

        CommandResult listDisplaysResult = runHostCommand("cvd display list");
        if (!CommandStatus.SUCCESS.equals(listDisplaysResult.getStatus())) {
            CLog.e("Failed to run list displays command:%s\n%s",
                   listDisplaysResult.getStdout(),
                   listDisplaysResult.getStderr());
            return null;
        }

        CLog.i("List displays output: %s\n%s",
               listDisplaysResult.getStdout(),
               listDisplaysResult.getStderr());

        String output = listDisplaysResult.getStdout();
        return parseDisplayInfos(output);
    }

    public boolean addDisplay(DisplayInfo info) {
        StringBuilder commandBuilder = new StringBuilder();
        commandBuilder.append("cvd display add ");
        commandBuilder.append(String.format(" --width=%d", info.width));
        commandBuilder.append(String.format(" --height=%d", info.height));
        CommandResult addDisplayResult = runHostCommand(commandBuilder.toString());
        if (!CommandStatus.SUCCESS.equals(addDisplayResult.getStatus())) {
            CLog.e("Failed to run add display command:%s\n%s",
                   addDisplayResult.getStdout(),
                   addDisplayResult.getStderr());
            return false;
        }
        return true;
    }

    public boolean removeDisplay(int displayIndex) {
        CommandResult removeDisplayResult = runHostCommand(String.format("cvd display remove %d", displayIndex));
        if (!CommandStatus.SUCCESS.equals(removeDisplayResult.getStatus())) {
            CLog.e("Failed to run remove display command:%s\n%s",
                   removeDisplayResult.getStdout(),
                   removeDisplayResult.getStderr());
            return false;
        }
        return true;
    }

    @Test
    public void testListDisplays() throws Exception {
        // TODO: move the above into RemoteAndroidVirtualDevice?
        //if (!(getDevice() instanceof RemoteAndroidVirtualDevice)) {
        //    return;
        //}

        List<DisplayInfo> displays = getDisplays();
        assertThat(displays).isNotNull();
        assertThat(displays).isNotEmpty();

        DisplayInfo newDisplay1 = new DisplayInfo(600, 600);
        assertThat(addDisplay(newDisplay1)).isTrue();

        displays = getDisplays();
        assertThat(displays).isNotNull();
        assertThat(displays).contains(newDisplay1);

        assertThat(removeDisplay(displays.size() - 1)).isTrue();
    }
}
