package com.android.cuttlefish.tests;

import static org.junit.Assert.assertEquals;

import com.android.tradefed.device.DeviceNotAvailableException;
import com.android.tradefed.device.ITestDevice;

public class FactoryResetUtils {

    private static final String TMP_GUEST_FILE_PATH = "/data/check_factory_reset.txt";

    public static void createTemporaryGuestFile(ITestDevice device)
            throws DeviceNotAvailableException {
        device.enableAdbRoot();
        device.executeShellV2Command("touch " + TMP_GUEST_FILE_PATH);

        assertTemporaryGuestFileExists(device, true);
    }

    public static void assertTemporaryGuestFileExists(ITestDevice device, boolean exists)
            throws DeviceNotAvailableException {
        assertEquals(
                String.format(
                        "Expected file %s %s",
                        TMP_GUEST_FILE_PATH,
                        (exists ? "exists" : "not exists")),
                exists,
                device.doesFileExist(TMP_GUEST_FILE_PATH));
    }
}
