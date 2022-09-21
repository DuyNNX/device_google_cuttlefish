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

import com.android.cuttlefish.tests.utils.CuttlefishHostTest;
import com.android.tradefed.device.DeviceNotAvailableException;
import com.android.tradefed.log.LogUtil.CLog;
import com.android.tradefed.testtype.DeviceJUnit4ClassRunner;
import com.android.tradefed.testtype.junit4.BaseHostJUnit4Test;
import com.android.tradefed.util.CommandResult;
import com.android.tradefed.util.CommandStatus;
import com.google.common.base.Strings;
import com.google.common.collect.MapDifference;
import com.google.common.collect.Maps;

import java.io.BufferedReader;
import java.io.FileNotFoundException;
import java.io.InputStreamReader;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.HashMap;
import java.util.Iterator;
import java.util.List;
import java.util.Map;
import java.util.Objects;

import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;
import org.junit.Before;
import org.junit.Test;
import org.junit.runner.RunWith;

/**
 * Tests that a Cuttlefish device can interactively connect and disconnect displays.
 */
@RunWith(DeviceJUnit4ClassRunner.class)
public class CuttlefishDisplayHotplugTest extends CuttlefishHostTest {

    private static final long DEFAULT_TIMEOUT_MS = 5000;

    private static final String CVD_BINARY_BASENAME = "cvd";

    private CommandResult runCvdCommand(String... command) throws FileNotFoundException {
        String cvdBinary = runner.getHostBinaryPath(CVD_BINARY_BASENAME);

        ArrayList<String> fullCommand = new ArrayList<String>(Arrays.asList(command));
        fullCommand.add(0, cvdBinary);
        return runner.run(DEFAULT_TIMEOUT_MS, fullCommand.toArray(new String[0]));
    }

    public static class DisplayInfo {
        public int id;
        public int width;
        public int height;

        public DisplayInfo(int id, int width, int height) {
            this.id = id;
            this.width = width;
            this.height = height;
        }

        @Override
        public boolean equals(Object obj) {
            if (obj == null) {
                return false;
            }
            if (!(obj instanceof DisplayInfo)) {
                return false;
            }
            final DisplayInfo other = (DisplayInfo) obj;
            return this.id == other.id &&
                   this.width == other.width &&
                   this.height == other.height;
        }

        @Override
        public int hashCode() {
            return Objects.hash(this.id, this.width, this.height);
        }

        @Override
        public String toString(){
            return "Display{id:" + this.id + " w:" + this.width + " h:" + this.height + "}";
        }
    }

    /**
     * Expected input JSON format:
     *
     *   {
     *     "displays" : {
     *       "<display id>": {
     *         "mode": {
     *           "windowed": [
     *             <width>,
     *             <height>,
     *           ],
     *         },
     *         ...
     *       },
     *       ...
     *     }
     *   }
     *
     */
    private Map<Integer, DisplayInfo> parseDisplayInfos(String inputJson) {
        if (Strings.isNullOrEmpty(inputJson)) {
            CLog.w("Failed to parse display info: null input string.");
            return null;
        }

        Map<Integer, DisplayInfo> displayInfos = new HashMap<Integer, DisplayInfo>();

        try {
            JSONObject json = new JSONObject(inputJson);
            JSONObject jsonDisplays = json.getJSONObject("displays");
            for (Iterator<String> keyIt = jsonDisplays.keys(); keyIt.hasNext(); ) {
                String displayNumberString = keyIt.next();

                JSONObject jsonDisplay = jsonDisplays.getJSONObject(displayNumberString);
                JSONObject jsonDisplayMode = jsonDisplay.getJSONObject("mode");
                JSONArray jsonDisplayModeWindowed = jsonDisplayMode.getJSONArray("windowed");

                int id = Integer.parseInt(displayNumberString);
                int w = jsonDisplayModeWindowed.getInt(0);
                int h = jsonDisplayModeWindowed.getInt(1);

                displayInfos.put(id, new DisplayInfo(id, w, h));
            }
        } catch (JSONException e) {
            CLog.w("Failed to extract display info from JSON: %s", inputJson);
            return null;
        }

        return displayInfos;
    }

    public Map<Integer, DisplayInfo> getDisplays() throws FileNotFoundException {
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

    public boolean addDisplay(int width, int height) throws FileNotFoundException {
        CommandResult addDisplayResult =
            runCvdCommand("display",
                          "add",
                          String.format("--width=%d", width),
                          String.format("--height=%d", height));

        if (!CommandStatus.SUCCESS.equals(addDisplayResult.getStatus())) {
            CLog.e("Failed to run add display command:%s\n%s",
                   addDisplayResult.getStdout(),
                   addDisplayResult.getStderr());
            return false;
        }
        return true;
    }

    public boolean removeDisplay(int displayId) throws FileNotFoundException {
        CommandResult removeDisplayResult =
            runCvdCommand("display",
                          "remove",
                          String.valueOf(displayId));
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
        Map<Integer, DisplayInfo> originalDisplays = getDisplays();
        assertThat(originalDisplays).isNotNull();
        assertThat(originalDisplays).isNotEmpty();

        assertThat(addDisplay(600, 500)).isTrue();

        Map<Integer, DisplayInfo> addedDisplays = getDisplays();
        assertThat(addedDisplays).isNotNull();

        MapDifference<Integer, DisplayInfo> addedDisplaysDiff =
            Maps.difference(addedDisplays, originalDisplays);
        assertThat(addedDisplaysDiff.entriesOnlyOnLeft()).hasSize(1);
        assertThat(addedDisplaysDiff.entriesOnlyOnRight()).isEmpty();

        DisplayInfo addedDisplay = addedDisplaysDiff.entriesOnlyOnLeft().values().iterator().next();
        assertThat(addedDisplay.width).isEqualTo(600);
        assertThat(addedDisplay.height).isEqualTo(500);

        assertThat(removeDisplay(addedDisplay.id)).isTrue();

        Map<Integer, DisplayInfo> removedDisplays = getDisplays();
        assertThat(removedDisplays).isNotNull();

        MapDifference<Integer, DisplayInfo> removedDisplaysDiff =
            Maps.difference(removedDisplays, originalDisplays);
        assertThat(removedDisplaysDiff.entriesOnlyOnLeft()).isEmpty();
        assertThat(removedDisplaysDiff.entriesOnlyOnRight()).isEmpty();
    }
}
