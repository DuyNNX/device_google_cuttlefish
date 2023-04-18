/*
 * Copyright (C) 2023 The Android Open Source Project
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

import static org.junit.Assert.assertTrue;

import com.android.tradefed.config.Option;
import com.android.tradefed.device.DeviceNotAvailableException;
import com.android.tradefed.device.ITestDevice;
import com.android.tradefed.device.ITestDevice.RecoveryMode;
import com.android.tradefed.device.TestDeviceOptions;
import com.android.tradefed.device.cloud.GceAvdInfo;
import com.android.tradefed.device.cloud.GceAvdInfo.GceStatus;
import com.android.tradefed.device.cloud.GceManager;
import com.android.tradefed.device.cloud.GceSshTunnelMonitor;
import com.android.tradefed.device.cloud.RemoteAndroidVirtualDevice;
import com.android.tradefed.invoker.IInvocationContext;
import com.android.tradefed.log.LogUtil.CLog;
import com.android.tradefed.result.ByteArrayInputStreamSource;
import com.android.tradefed.result.CollectingTestListener;
import com.android.tradefed.result.FailureDescription;
import com.android.tradefed.result.ITestInvocationListener;
import com.android.tradefed.device.cloud.OxygenUtil;
import com.android.tradefed.device.DeviceManager;
import com.android.tradefed.device.IDeviceManager;
import com.android.tradefed.config.GlobalConfiguration;

import com.android.tradefed.result.InputStreamSource;
import com.android.tradefed.result.LogDataType;
import com.android.tradefed.result.TestDescription;
import com.android.tradefed.testtype.junit4.BaseHostJUnit4Test;
import com.android.tradefed.testtype.DeviceJUnit4ClassRunner;

import com.android.tradefed.build.IBuildInfo;
import com.android.tradefed.command.remote.DeviceDescriptor;
import com.android.tradefed.config.Option;
import com.android.tradefed.config.OptionClass;
import com.android.tradefed.device.IManagedTestDevice;
import com.android.tradefed.device.RemoteAvdIDevice;
import com.android.tradefed.device.TcpDevice;
import com.android.tradefed.result.error.DeviceErrorIdentifier;
import com.android.tradefed.result.error.ErrorIdentifier;
import com.android.tradefed.result.proto.TestRecordProto.FailureStatus;
import com.android.tradefed.util.MultiMap;

import org.junit.Assert;
import org.junit.Assume;
import org.junit.Test;
import org.junit.runner.RunWith;

import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Random;
import java.util.concurrent.locks.Lock;
import java.util.concurrent.locks.ReentrantLock;
import java.io.File;
import com.google.common.net.HostAndPort;
import com.android.tradefed.targetprep.TargetSetupError;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.TimeUnit;
import static org.junit.Assert.fail;
import java.util.concurrent.Executors;
import java.util.concurrent.atomic.AtomicInteger;

/**
 * Test powerwash function.
 *
 * <p>* This test resets the device thus it should not run with other tests in the same test suite
 * to avoid unexpected behavior.
 *
 * <p>* The test logic relies on powerwash_cvd tool, so it can only run in a test lab setup.
 */
@RunWith(DeviceJUnit4ClassRunner.class)
public class CuttlefishReliabilityTest extends BaseHostJUnit4Test {

    final Lock lock = new ReentrantLock();

    @Option(
            name = "test-count",
            description = "Number of times to powerwash the device and reboot.")
    private int mTestCount = 1;

    @Option(
            name = "force-remote-avd-type",
            description = "Force to check device type of RemoteAndroidVirtualDevice.")
    private boolean mForceRemoteAvdType = false;
    private List<GceAvdInfo> mGceAvds = new ArrayList<>();
    private List<GceManager> mGceHandlers = new ArrayList<>();
    private List<GceSshTunnelMonitor> mGceSshMonitors = new ArrayList<>();
    private List<ITestDevice> mDevices = new ArrayList<>();
    private List<String> mInitialSerials = new ArrayList<>();
    private String mErrorMessage = null;


    private final int NUM_THREADS = 10;
    private final int NUM_CALLS_PER_THREAD = 10;
    private final double MAX_ERROR_RATE = 0.02;

    GceManager createGceHandler(DeviceDescriptor desc, TestDeviceOptions options, IBuildInfo info) {
        return new GceManager(desc, options, info);
    }

    /** Create the {@link GceSshTunnelMonitor} that will manage the ssh bridge to the avd device. */
    public GceSshTunnelMonitor createGceSshMonitor(
            ITestDevice device,
            IBuildInfo info,
            HostAndPort hostAndPort,
            TestDeviceOptions options) {
        return new GceSshTunnelMonitor(device, info, hostAndPort, options);
    }

    @Test
    public void testCuttlefishBootReliability() throws Exception {
        ExecutorService executorService = Executors.newFixedThreadPool(NUM_THREADS);
        int numCalls = NUM_THREADS * NUM_CALLS_PER_THREAD;
        AtomicInteger numErrors = new AtomicInteger(0);
        AtomicInteger count = new AtomicInteger(0);
        for (int i = 0; i < numCalls; i++) {
            executorService.submit(() -> {
                CLog.v("Attempt #" + count.incrementAndGet());
                try {
                    // call your function with appropriate parameters
                    launchCuttlefish();
                } catch (Exception e) {
                    // if an error occurs, increment the error count
                    numErrors.incrementAndGet();
                } finally {
                    // tear down
                }
            });


        }
        executorService.shutdown();
        executorService.awaitTermination(2, TimeUnit.HOURS);

        double errorRate = (double) numErrors.get() / numCalls;
        if (errorRate > MAX_ERROR_RATE) {
            fail("Function stability test failed. Error rate: " + errorRate);
        }
    }

    public void launchCuttlefish() throws Exception {
        GceAvdInfo gceAvd;
        GceSshTunnelMonitor gceSshMonitor = null;
        RemoteAndroidVirtualDevice device = null;
        GceManager gceHandler =
                createGceHandler(
                        getDevice().getDeviceDescriptor(),
                        getDevice().getOptions(),
                        getBuild());
        String initialSerial = String.format("gce-device-%s", new Random().nextDouble());
        CLog.v("initialSerial: " + initialSerial);
        try {
            // launch GCE
            try {
                gceAvd =
                        gceHandler.startGce();
            } catch (TargetSetupError e) {
                if (getDevice().getOptions().useOxygen()) {
                    OxygenUtil util = new OxygenUtil();
                }
                CLog.e("============ Failed to lease device: %s", e.getMessage());
                mErrorMessage = e.getMessage();

                throw new DeviceNotAvailableException(
                        "Exception during AVD GCE startup",
                        e,
                        getDevice().getSerialNumber(),
                        e.getErrorId());
            }

            if (GceStatus.BOOT_FAIL.equals(gceAvd.getStatus())) {
                if (gceAvd.getErrors() != null) {

                }
                return;
            }
            RemoteAvdIDevice idevice = new RemoteAvdIDevice(initialSerial);

            IDeviceManager manager = GlobalConfiguration.getDeviceManagerInstance();
            ((DeviceManager) manager).addAvailableDevice(idevice);
            device =
                    (RemoteAndroidVirtualDevice)
                            manager.forceAllocateDevice(idevice.getSerialNumber());

            gceSshMonitor =
                    createGceSshMonitor(
                            device, getBuild(), gceAvd.hostAndPort(), getDevice().getOptions());
            gceSshMonitor.start();

            if (device instanceof RemoteAndroidVirtualDevice) {
                CLog.i("Setting device ssh monitor with test ssh monitor.");
                device.setGceSshMonitor(gceSshMonitor);
            }

            // check if device is online after GCE bringup, i.e. if adb is broken
            CLog.v("Waiting for device %s online", device.getSerialNumber());
            device.setRecoveryMode(RecoveryMode.ONLINE);
            try {
                device.waitForDeviceOnline();
                CLog.i(
                        "Device is still online, version: %s",
                        device.getProperty("ro.system.build.version.incremental"));
            } catch (DeviceNotAvailableException dnae) {
                String message = "AVD GCE not online after startup";
                CLog.e(message);
                CLog.e(dnae);
                FailureDescription failure =
                        FailureDescription.create(message)
                                .setCause(dnae)
                                .setErrorIdentifier(dnae.getErrorId());
            }
        } finally {
            if (gceHandler != null) {
                // Stop the bridge
                if (gceSshMonitor != null) {
                    gceSshMonitor.shutdown();
                    try {
                        gceSshMonitor.joinMonitor();
                    } catch (InterruptedException e1) {
                        CLog.i("Interrupted while waiting for GCE SSH monitor to shutdown.");
                    }
                }

                gceHandler.cleanUp();
            }
        }

//        lock.lock();
//        try {
//            mGceAvds.add(gceAvd);
//            mGceSshMonitors.add(gceSshMonitor);
//            mGceHandlers.add(gceHandler);
//            mInitialSerials.add(initialSerial);
//            mDevices.add(device);
//        } finally {
//            lock.unlock();
//        }
        return;
    }

    public void tearDownCuttlefish() throws Exception {

    }
}
