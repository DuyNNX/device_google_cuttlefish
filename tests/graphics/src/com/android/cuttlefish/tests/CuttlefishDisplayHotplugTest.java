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
import com.android.cuttlefish.tests.utils.CuttlefishHostTest;
import com.google.common.base.Strings;

import java.io.BufferedReader;
import java.io.FileNotFoundException;
import java.io.InputStreamReader;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;

import org.junit.Before;
import org.junit.Test;
import org.junit.runner.RunWith;
import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

/**
 * Tests that a Cuttlefish device can interactively connect and disconnect displays.
 */
@RunWith(DeviceJUnit4ClassRunner.class)
public class CuttlefishDisplayHotplugTest extends CuttlefishHostTest {

    private static final long DEFAULT_TIMEOUT_MS = 5000;

    @Before
    public void setUp() throws Exception {
        super.setUp();
    }

    private static final String CVD_BINARY_BASENAME = "cvd";

    private CommandResult runCvdCommand(String... command) {
        String cvdBinary;
        try {
            cvdBinary = runner.getHostBinaryPath(CVD_BINARY_BASENAME);
        } catch (FileNotFoundException e) {
            CommandResult commandResult = new CommandResult();
            commandResult.setStderr("Failed to find cvd binary.");
            commandResult.setStdout("Failed to find cvd binary.");
            commandResult.setStatus(CommandStatus.FAILED);
            return commandResult;
        }

        ArrayList<String> fullCommand = new ArrayList<String>(Arrays.asList(command));
        fullCommand.add(0, cvdBinary);
        return runner.run(DEFAULT_TIMEOUT_MS, fullCommand.toArray(new String[0]));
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
        CommandResult listDisplaysResult =
            runCvdCommand("display",
                          "list");
        if (!CommandStatus.SUCCESS.equals(listDisplaysResult.getStatus())) {
            CLog.e("Failed to run list displays command:%s\n%s",
                   listDisplaysResult.getStdout(),
                   listDisplaysResult.getStderr());
            return null;
        }
        return parseDisplayInfos(listDisplaysResult.getStdout());
    }

    public boolean addDisplay(DisplayInfo info) {
        CommandResult addDisplayResult =
            runCvdCommand("display",
                          "add",
                          String.format("--width=%d", info.width),
                          String.format("--height=%d", info.height));

        if (!CommandStatus.SUCCESS.equals(addDisplayResult.getStatus())) {
            CLog.e("Failed to run add display command:%s\n%s",
                   addDisplayResult.getStdout(),
                   addDisplayResult.getStderr());
            return false;
        }
        return true;
    }

    public boolean removeDisplay(int displayIndex) {
        CommandResult removeDisplayResult =
            runCvdCommand("display",
                          "remove",
                          String.valueOf(displayIndex)); 
        if (!CommandStatus.SUCCESS.equals(removeDisplayResult.getStatus())) {
            CLog.e("Failed to run remove display command:%s\n%s",
                   removeDisplayResult.getStdout(),
                   removeDisplayResult.getStderr());
            return false;
        }
        return true;
    }

    @Test
    public void testDisplayHotplug() throws Exception {
        List<DisplayInfo> originalDisplays = getDisplays();
        assertThat(originalDisplays).isNotNull();
        assertThat(originalDisplays).isNotEmpty();

        DisplayInfo newDisplay1 = new DisplayInfo(600, 600);
        assertThat(addDisplay(newDisplay1)).isTrue();

        List<DisplayInfo> displays = getDisplays();
        assertThat(displays).isNotNull();
        assertThat(displays).contains(newDisplay1);

        assertThat(removeDisplay(displays.size() - 1)).isTrue();

        displays = getDisplays();
        assertThat(displays).containsExactlyElementsIn​(originalDisplays);
    }
}
