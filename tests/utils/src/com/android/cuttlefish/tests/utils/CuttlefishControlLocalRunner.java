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

package com.android.cuttlefish.tests.utils;

import com.android.tradefed.device.ITestDevice;
import com.android.tradefed.invoker.TestInformation;
import com.android.tradefed.log.LogUtil.CLog;
import com.android.tradefed.util.CommandResult;
import com.android.tradefed.util.IRunUtil;
import com.android.tradefed.util.RunUtil;

import java.io.File;
import java.io.FileNotFoundException;
import java.nio.file.Path;
import java.nio.file.Paths;

import org.junit.Assert;

public class CuttlefishControlLocalRunner extends CuttlefishControlRunner {

    private ITestDevice testDevice;

    private TestInformation testInformation;

    private String runtimeDirectoryPath;

    public CuttlefishControlLocalRunner(ITestDevice testDevice, TestInformation testInformation) throws Exception {
        super();

        this.testDevice = testDevice;
        this.testInformation = testInformation;

        String configPath = System.getProperty("user.home") + "/cuttlefish_runtime/cuttlefish_config.json";
        File file = new File(configPath);
        if (!file.exists()) {
            configPath = "/tmp/acloud_cvd_temp/local-instance-1/cuttlefish_runtime/instances/cvd-1/cuttlefish_config.json";
            file = new File(configPath);
            Assert.assertTrue(file.exists());
        }
        runUtil.setEnvVariable("CUTTLEFISH_CONFIG_FILE", configPath);

        this.runtimeDirectoryPath = Path.of(configPath).getParent().toString();
    }

    @Override
    public CommandResult run(long timeout, String... command) {
        return runUtil.runTimedCmd(timeout, command);
    }

    @Override
    public String getHostBinaryPath(String basename) throws FileNotFoundException {
        return testInformation.getDependencyFile(basename, false).getAbsolutePath();
    }

    @Override
    public String getHostRuntimePath(String basename) throws FileNotFoundException {
        return Paths.get(this.runtimeDirectoryPath, basename).toAbsolutePath().toString();
    }
}