/*
 * Copyright (C) 2024 The Android Open Source Project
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

package com.android.javacard.jcproxy;

import com.licel.jcardsim.smartcardio.CardSimulator;

public class KeymintOEMProvision extends KeymintProvision {
    public static final byte INS_PROVISION_ATTEST_IDS_CMD = 0x03;
    public static final byte INS_PROVISION_OEM_ROOT_PUBLIC_KEY_CMD = 0x0B;
    public static final byte INS_PROVISION_PRESHARED_SECRET_CMD = 0x0F;
    public static final byte INS_OEM_LOCK_PROVISIONING_CMD = 0x11;
    public static final byte INS_PROVISION_SECURE_BOOT_MODE_CMD = 0x12;

    private static final String OEM_ROOT_PUB_KEY =
        "04A7F74EF221DD1FDB1987BF3805ED4E8284AF9299367EB8BADA59FED6387060DAD505F283F60BD282CB8E21"
        + "F5F752FF82"
        + "55CAF257078EEA7AB0825984E775FBB2";

    private static final String OEM_ROOT_KEY = "83" +          // array(3)
                                               "A4" +          // map(4) - KeyParameters
                                               "1A10000002" +  // unsigned(268435458)
                                               "03" +          // unsigned(3)
                                               "1A20000005" +  // unsigned(536870917)
                                               "41" +          // bytes(1)
                                               "04" +          // 0x04
                                               "1A1000000A" +  // unsigned(268435466)
                                               "01" +          // unsigned(1)
                                               "1A20000001" +  // unsigned(536870913)
                                               "41" +          // bytes(1)
                                               "03" +          // 0x03
                                               "03" +          // unsigned(3) - KeyFormat(RAW)
                                               "5841" +        // bytes(65)   - public key
                                               OEM_ROOT_PUB_KEY;

    // TODO Fetch Attest IDs and Pre shared secret from guest.
    private static final String ATTEST_IDS =
        "81a91a900002c64767656e657269631a900002c74b76736f635f7838365f36341a900002ca4f383637343030"
        + "3032323034373139391a900002cc46476f6f676c651a900002cb4f3030303030303030303030303030301a90"
        + "0002cd57437574746c6566697368207838365f36342070686f6e651a900002c854616f73705f63665f783836"
        + "5f36345f70686f6e651a900002d34f3030303030303030303030303030311a900002c950435554544c454649"
        + "5348435644303131";

    private static final String PRE_SHARED_SECRET =
        "8158200000000000000000000000000000000000000000000000000000000000000000";

    // TODO Sign OEM lock message with its private key
    private static final String OEM_LOCK =
        "8158483046022100dea8bbb13c459f2988647bc186d30d721c941611e1fbc6598c12c0dc4c0b850a022100af"
        + "0ab79eba5636eb9f8fcb0ad6642dc3c1260bec293481c125c53f19b6ea0808";

    private static final byte SECURE_BOOT_MODE = 0x00;  // not fused.

    KeymintOEMProvision(CardSimulator simulator) { super(simulator); }

    @Override
    public void provision() {
        // Provision of attest ids comes from HAL
        // provisionAttestIds();
        // provisionPreSharedKey();
        provisionOemRootKey();
        provisionSecureBoot();
        // provisionOEMLock();
    }

    public void provisionAttestIds() {
        byte[] apdu = ByteArrayConverter.hexStringToByteArray(ATTEST_IDS);
        transmit(INS_PROVISION_ATTEST_IDS_CMD, apdu);
    }

    public void provisionPreSharedKey() {
        byte[] apdu = ByteArrayConverter.hexStringToByteArray(PRE_SHARED_SECRET);
        transmit(INS_PROVISION_PRESHARED_SECRET_CMD, apdu);
    }

    public void provisionOemRootKey() {
        byte[] apdu = ByteArrayConverter.hexStringToByteArray(OEM_ROOT_KEY);
        transmit(INS_PROVISION_OEM_ROOT_PUBLIC_KEY_CMD, apdu);
    }

    public void provisionSecureBoot() {
        byte[] apdu = new byte[2];
        apdu[0] = (byte)0x81;  // Array of 1
        apdu[1] = SECURE_BOOT_MODE;
        transmit(INS_PROVISION_SECURE_BOOT_MODE_CMD, apdu);
    }

    public void provisionOEMLock() {
        byte[] apdu = ByteArrayConverter.hexStringToByteArray(OEM_LOCK);
        transmit(INS_OEM_LOCK_PROVISIONING_CMD, apdu);
    }
}
