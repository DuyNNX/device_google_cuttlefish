/*
 * Copyright (C) 2019 The Android Open Source Project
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

'use strict';

// The app starts by showing the device list
showDeviceListUI();
let listDevicesUrl = websocketUrl('list_devices');
let deviceConnectCb = dev_id => {
    showDeviceControlUI();
    let deviceControlApp = new DeviceControlApp();
    deviceControlApp.ConnectDevice(dev_id);
};
let deviceListApp =
    new DeviceListApp({websocketUrl: listDevicesUrl, deviceConnectCb});
deviceListApp.start();

function showDeviceListUI() {
    // Hide the device control screen
    document.getElementById('device-connection').style.visibility = 'none';
    // Show the device selection screen
    document.getElementById('device-selector').style.display = 'visible';
}

function showDeviceControlUI() {
    // Hide the device selection screen
    document.getElementById('device-selector').style.display = 'none';
    // Show the device control screen
    document.getElementById('device-connection').style.visibility = 'visible';
}

function websocketUrl(path) {
    return ((location.protocol == 'http:') ? 'ws:' : 'wss:') + location.host +
        '/' + path;
}

// We use ES5 classes to ensure it's supported by all browsers
function DeviceListApp({websocketUrl, deviceConnectCb}) {
    let app = {};
    // Public functions
    app.start =
        function() {
            // Get any devices that are already connected
            UpdateDeviceList();

            // Update the list at the user's request
            document.getElementById('refresh-list')
                .addEventListener('click', evt => UpdateDeviceList());
        }

    // Private functions
    function UpdateDeviceList() {
        let ws = new WebSocket(websocketUrl);
        ws.onopen = () => {
            ws.send('give me those device ids');
        };
        ws.onmessage = msg => {
            let device_ids = JSON.parse(msg.data);
            ShowNewDeviceList(device_ids);
        };
    }

    function ShowNewDeviceList(device_ids) {
        let ul = document.getElementById('device-list');
        ul.innerHTML = '';
        let count = 1;
        let device_to_button_map = {};
        for (const dev_id of device_ids) {
            const button_id = 'connect_' + count++;
            ul.innerHTML +=
                ('<li class="device_entry" title="Connect to ' + dev_id + '">' +
                    dev_id + '<button id="' + button_id + '" >Connect</button></li>');
            device_to_button_map[dev_id] = button_id;
        }

        for (const [dev_id, button_id] of Object.entries(device_to_button_map)) {
            document.getElementById(button_id).addEventListener(
                'click', evt => deviceConnectCb(dev_id));
        }
    }

    return app;
}  // DeviceListApp

function DeviceControlApp() {
    let app = {};

    // Private fields
    let deviceConnection = {};
    let currentRotation = 0;
    let displayDescriptions = [];
    let animateDeviceStatusMessage = {};
    let buttons = {};

    // Public functions
    app.ConnectDevice =
        async function(device_id) {
            console.log('Connect: ' + device_id);
            let keyboardCaptureCtrl = createToggleControl(
                document.getElementById('keyboard-capture-control'), 'keyboard');
            let micCaptureCtrl = createToggleControl(
                document.getElementById('mic-capture-control'), 'mic');
            keyboardCaptureCtrl.OnClick(enabled => onKeyboardCaptureToggle(enabled));
            micCaptureCtrl.OnClick(enabled => onMicCaptureToggle(enabled));

            // Hide the device selection screen
            document.getElementById('device-selector').style.display = 'none';
            // Show the device control screen
            document.getElementById('device-connection').style.visibility = 'visible';

            // Prepare messages in case of connection failure
            let connectionAttemptDuration = 0;
            const intervalMs = 500;
            let deviceStatusEllipsisCount = 0;
            animateDeviceStatusMessage = setInterval(function() {
                connectionAttemptDuration += intervalMs;
                if (connectionAttemptDuration > 30000) {
                    document.getElementById('status-message').className = 'error';
                    document.getElementById('status-message').textContent =
                        'Connection should have occurred by now. ' +
                        'Please attempt to restart the guest device.';
                } else {
                    if (connectionAttemptDuration > 15000) {
                        document.getElementById('status-message').textContent =
                            'Connection is taking longer than expected';
                    } else {
                        document.getElementById('status-message').textContent =
                            'Connecting to device';
                    }
                    deviceStatusEllipsisCount = (deviceStatusEllipsisCount + 1) % 4;
                    document.getElementById('status-message').textContent +=
                        '.'.repeat(deviceStatusEllipsisCount);
                }
            }, intervalMs);

            let options = {
                wsUrl: websocketUrl('connect_client'),
            };

            try {
                let webrtcModule = await import('./cf_webrtc.js');
                deviceConnection = await webrtcModule.Connect(device_id, options);
                console.log('Device description: ', deviceConnection.description);
                UIChangesOnConnected();
                deviceConnection.onControlMessage(onControlMessage);
            } catch (e) {
                console.error('Unable to connect: ', e);
                showWebrtcError();
            }
        }


    function
    UIChangesOnConnected() {
        window.onresize = resizeDeviceDisplays;
        // Set up control panel buttons
        buttons = {};
        buttons['power'] = createControlPanelButton(
            'power', 'Power', 'power_settings_new', onControlPanelButton);
        buttons['home'] =
            createControlPanelButton('home', 'Home', 'home', onControlPanelButton);
        buttons['menu'] =
            createControlPanelButton('menu', 'Menu', 'menu', onControlPanelButton);
        buttons['rotate'] = createControlPanelButton(
            'rotate', 'Rotate', 'screen_rotation', onRotateButton);
        buttons['rotate'].adb = true;
        buttons['volumemute'] = createControlPanelButton(
            'volumemute', 'Volume Mute', 'volume_mute', onControlPanelButton);
        buttons['volumedown'] = createControlPanelButton(
            'volumedown', 'Volume Down', 'volume_down', onControlPanelButton);
        buttons['volumeup'] = createControlPanelButton(
            'volumeup', 'Volume Up', 'volume_up', onControlPanelButton);
        createModalButton(
            'device-details-button', 'device-details-modal',
            'device-details-close');
        createModalButton(
            'bluetooth-console-button', 'bluetooth-console-modal',
            'bluetooth-console-close');

        if (deviceConnection.description.custom_control_panel_buttons.length > 0) {
            document.getElementById('control-panel-custom-buttons').style.display =
                'flex';
            for (const button of
                deviceConnection.description.custom_control_panel_buttons) {
                if (button.shell_command) {
                    // This button's command is handled by sending an ADB shell command.
                    buttons[button.command] = createControlPanelButton(
                        button.command, button.title, button.icon_name,
                        e => onCustomShellButton(button.shell_command, e),
                        'control-panel-custom-buttons');
                    buttons[button.command].adb = true;
                } else if (button.device_states) {
                    // This button corresponds to variable hardware device state(s).
                    buttons[button.command] = createControlPanelButton(
                        button.command, button.title, button.icon_name,
                        getCustomDeviceStateButtonCb(button.device_states),
                        'control-panel-custom-buttons');
                    for (const device_state of button.device_states) {
                        // hinge_angle is currently injected via an adb shell command that
                        // triggers a guest binary.
                        if ('hinge_angle_value' in device_state) {
                            buttons[button.command].adb = true;
                        }
                    }
                } else {
                    // This button's command is handled by custom action server.
                    buttons[button.command] = createControlPanelButton(
                        button.command, button.title, button.icon_name,
                        onControlPanelButton, 'control-panel-custom-buttons');
                }
            }
        }

        // Set up displays
        createDeviceDisplays();

        // Set up audio
        const deviceAudio = document.getElementById('device-audio');
        for (const audio_desc of deviceConnection.description.audio_streams) {
            let stream_id = audio_desc.stream_id;
            deviceConnection.getStream(stream_id)
                .then(stream => {
                    deviceAudio.srcObject = stream;
                })
                .catch(e => console.error('Unable to get audio stream: ', e));
        }

        // Set up touch input
        startMouseTracking();

        updateDeviceHardwareDetails(deviceConnection.description.hardware);
        updateDeviceDisplayDetails(deviceConnection.description.displays[0]);

        // Show the error message and disable buttons when the WebRTC connection
        // fails.
        deviceConnection.onConnectionStateChange(state => {
            if (state == 'disconnected' || state == 'failed') {
                showWebrtcError();
            }
        });

        let bluetoothConsole =
            cmdConsole('bluetooth-console-view', 'bluetooth-console-input');
        bluetoothConsole.addCommandListener(cmd => {
            let inputArr = cmd.split(' ');
            let command = inputArr[0];
            inputArr.shift();
            let args = inputArr;
            deviceConnection.sendBluetoothMessage(
                createRootcanalMessage(command, args));
        });
        deviceConnection.onBluetoothMessage(msg => {
            bluetoothConsole.addLine(decodeRootcanalMessage(msg));
        });
    }

    function showWebrtcError() {
	document.getElementById('status-message').className = 'error';
	document.getElementById('status-message').textContent =
	    'No connection to the guest device. ' +
	    'Please ensure the WebRTC process on the host machine is active.';
	document.getElementById('status-message').style.visibility = 'visible';
	const deviceDisplays = document.getElementById('device-displays');
	deviceDisplays.style.display = 'none';
	for (const [_, button] of Object.entries(buttons)) {
	    button.disabled = true;
	}
    }

    function getCustomDeviceStateButtonCb(device_states) {
        let states = device_states;
        let index = 0;
        return e => {
            if (e.type == 'mousedown') {
                // Reset any overridden device state.
                adbShell('cmd device_state state reset');
                // Send a device_state message for the current state.
                let message = {
                    command: 'device_state',
                    ...states[index],
                };
                deviceConnection.sendControlMessage(JSON.stringify(message));
                console.log(JSON.stringify(message));
                let lidSwitchOpen = null;
                if ('lid_switch_open' in states[index]) {
                    lidSwitchOpen = states[index].lid_switch_open;
                }
                let hingeAngle = null;
                if ('hinge_angle_value' in states[index]) {
                    hingeAngle = states[index].hinge_angle_value;
                    // TODO(b/181157794): Use a custom Sensor HAL for hinge_angle
                    // injection instead of this guest binary.
                    adbShell(
                        '/vendor/bin/cuttlefish_sensor_injection hinge_angle ' +
                        states[index].hinge_angle_value);
                }
                // Update the Device Details view.
                updateDeviceStateDetails(lidSwitchOpen, hingeAngle);
                // Cycle to the next state.
                index = (index + 1) % states.length;
            }
        }
    }

    function resizeDeviceDisplays() {
        const deviceDisplayPadding = 10;

        let deviceDisplayList = document.getElementsByClassName('device-display');
        let deviceDisplayVideoList =
            document.getElementsByClassName('device-display-video');

        const deviceDisplays = document.getElementById('device-displays');
        const rotationDegrees = getTransformRotation(deviceDisplays);
        const rotationRadians = rotationDegrees * Math.PI / 180;

        // Auto-scale the screen based on window size.
        let availableWidth = deviceDisplays.clientWidth;
        let availableHeight = deviceDisplays.clientHeight;

        // Reserve space for padding between the displays.
        availableWidth =
            availableWidth - (displayDescriptions.length * deviceDisplayPadding);

        // Loop once over all of the displays to compute the total space needed.
        let neededWidth = 0;
        let neededHeight = 0;
        for (let i = 0; i < deviceDisplayList.length; i++) {
            let deviceDisplayDescription = displayDescriptions[i];
            let deviceDisplayVideo = deviceDisplayVideoList[i];

            const originalDisplayWidth = deviceDisplayDescription.x_res;
            const originalDisplayHeight = deviceDisplayDescription.y_res;

            const neededBoundingBoxWidth =
                Math.abs(Math.cos(rotationRadians) * originalDisplayWidth) +
                Math.abs(Math.sin(rotationRadians) * originalDisplayHeight);
            const neededBoundingBoxHeight =
                Math.abs(Math.sin(rotationRadians) * originalDisplayWidth) +
                Math.abs(Math.cos(rotationRadians) * originalDisplayHeight);

            neededWidth = neededWidth + neededBoundingBoxWidth;
            neededHeight = Math.max(neededHeight, neededBoundingBoxHeight);
        }

        const scaling =
            Math.min(availableWidth / neededWidth, availableHeight / neededHeight);

        // Loop again over all of the displays to set the sizes and positions.
        let deviceDisplayLeftOffset = 0;
        for (let i = 0; i < deviceDisplayList.length; i++) {
            let deviceDisplay = deviceDisplayList[i];
            let deviceDisplayVideo = deviceDisplayVideoList[i];
            let deviceDisplayDescription = displayDescriptions[i];

            const originalDisplayWidth = deviceDisplayDescription.x_res;
            const originalDisplayHeight = deviceDisplayDescription.y_res;

            const scaledDisplayWidth = originalDisplayWidth * scaling;
            const scaledDisplayHeight = originalDisplayHeight * scaling;

            const neededBoundingBoxWidth =
                Math.abs(Math.cos(rotationRadians) * originalDisplayWidth) +
                Math.abs(Math.sin(rotationRadians) * originalDisplayHeight);
            const neededBoundingBoxHeight =
                Math.abs(Math.sin(rotationRadians) * originalDisplayWidth) +
                Math.abs(Math.cos(rotationRadians) * originalDisplayHeight);

            const scaledBoundingBoxWidth = neededBoundingBoxWidth * scaling;
            const scaledBoundingBoxHeight = neededBoundingBoxHeight * scaling;

            const offsetX = (scaledBoundingBoxWidth - scaledDisplayWidth) / 2;
            const offsetY = (scaledBoundingBoxHeight - scaledDisplayHeight) / 2;

            deviceDisplayVideo.style.width = scaledDisplayWidth;
            deviceDisplayVideo.style.height = scaledDisplayHeight;
            deviceDisplayVideo.style.transform = `translateX(${offsetX}px) ` +
                `translateY(${offsetY}px) ` +
                `rotateZ(${rotationDegrees}deg) `;

            deviceDisplay.style.left = `${deviceDisplayLeftOffset}px`;
            deviceDisplay.style.width = scaledBoundingBoxWidth;
            deviceDisplay.style.height = scaledBoundingBoxHeight;

            deviceDisplayLeftOffset = deviceDisplayLeftOffset + deviceDisplayPadding +
                scaledBoundingBoxWidth;
        }
    }

    function getTransformRotation(element) {
        if (!element.style.textIndent) {
            return 0;
        }
        // Remove 'px' and convert to float.
        return parseFloat(element.style.textIndent.slice(0, -2));
    }

    function onControlMessage(message) {
        let message_data = JSON.parse(message.data);
        console.log(message_data)
        let metadata = message_data.metadata;
        if (message_data.event == 'VIRTUAL_DEVICE_BOOT_STARTED') {
            // Start the adb connection after receiving the BOOT_STARTED message.
            // (This is after the adbd start message. Attempting to connect
            // immediately after adbd starts causes issues.)
            initializeAdb();
        }
        if (message_data.event == 'VIRTUAL_DEVICE_SCREEN_CHANGED') {
            if (metadata.rotation != currentRotation) {
                // Animate the screen rotation.
                const targetRotation = metadata.rotation == 0 ? 0 : -90;

                $('#device-displays')
                    .animate(
                        {
                            textIndent: targetRotation,
                        },
                        {
                            duration: 1000,
                            step: (now, tween) => {
                                resizeDeviceDisplays();
                            },
                        });
            }

            currentRotation = metadata.rotation;
            updateDeviceDisplayDetails(
                {dpi: metadata.dpi, x_res: metadata.width, y_res: metadata.height});
        }
    }

    function updateDeviceStateDetails(lidSwitchOpen, hingeAngle) {
        let deviceStateDetailsTextLines = [];
        if (lidSwitchOpen != null) {
            let state = lidSwitchOpen ? 'Opened' : 'Closed';
            deviceStateDetailsTextLines.push(`Lid Switch - ${state}`);
        }
        if (hingeAngle != null) {
            deviceStateDetailsTextLines.push(`Hinge Angle - ${hingeAngle}`);
        }
        let deviceStateDetailsText = deviceStateDetailsTextLines.join('\n');
        DeviceDetailsUpdater()
            .setDeviceStateDetailsText(deviceStateDetailsText)
            .update();
    }

    function updateDeviceHardwareDetails(hardware) {
        let hardwareDetailsTextLines = [];
        Object.keys(hardware).forEach((key) => {
            let value = hardware[key];
            hardwareDetailsTextLines.push(`${key} - ${value}`);
        });

        let hardwareDetailsText = hardwareDetailsTextLines.join('\n');
        DeviceDetailsUpdater().setHardwareDetailsText(hardwareDetailsText).update();
    }

    function updateDeviceDisplayDetails(display) {
        let dpi = display.dpi;
        let x_res = display.x_res;
        let y_res = display.y_res;
        let rotated = currentRotation == 1 ? ' (Rotated)' : '';
        let displayDetailsText =
            `Display - ${x_res}x${y_res} (${dpi}DPI)${rotated}`;
        DeviceDetailsUpdater().setDisplayDetailsText(displayDetailsText).update();
    }

    function DeviceDetailsUpdater() {
        let element = document.getElementById('device-details-hardware');
        return {
            setHardwareDetailsText: function (text) {
                element.dataset.HardwareDetailsText = text;
                return this;
            },
            setDeviceStateDetailsText: function (text) {
                element.dataset.deviceStateDetailsText = text;
                return this;
            },
            setDisplayDetailsText: function (text) {
                element.dataset.displayDetailsText = text;
                return this;
            },
            update: function () {
                element.textContent =
                    [
                        element.dataset.hardwareDetailsText,
                        element.dataset.deviceStateDetailsText,
                        element.dataset.displayDetailsText,
                    ].filter(e => e /*remove empty*/)
                    .join('\n');
            },
        };
    }

    // Creates a <video> element and a <div> container element for each display.
    // The extra <div> container elements are used to maintain the width and
    // height of the device as the CSS 'transform' property used on the <video>
    // element for rotating the device only affects the visuals of the element
    // and not its layout.
    function createDeviceDisplays() {
        console.log('description: ', deviceConnection.description.displays);
        displayDescriptions = deviceConnection.description.displays;
        let anyDisplayLoaded = false;
        const deviceDisplays = document.getElementById('device-displays');
        for (const deviceDisplayDescription of displayDescriptions) {
            console.log('description: ', deviceDisplayDescription);
            let deviceDisplay = document.createElement('div');
            deviceDisplay.classList.add('device-display');
            // Start the screen as hidden. Only show when data is ready.
            deviceDisplay.style.visibility = 'hidden';

            let deviceDisplayVideo = document.createElement('video');
            deviceDisplayVideo.autoplay = true;
            deviceDisplayVideo.id = deviceDisplayDescription.stream_id;
            deviceDisplayVideo.classList.add('device-display-video');

            deviceDisplayVideo.addEventListener('loadeddata', (evt) => {
                if (!anyDisplayLoaded) {
                    anyDisplayLoaded = true;
                    onDeviceDisplayLoaded();
                }
            });

            deviceDisplay.appendChild(deviceDisplayVideo);
            deviceDisplays.appendChild(deviceDisplay);

            let stream_id = deviceDisplayDescription.stream_id;
            deviceConnection.getStream(stream_id)
                .then(stream => {
                    deviceDisplayVideo.srcObject = stream;
                })
                .catch(e => console.error('Unable to get display stream: ', e));
        }
    }

    function initializeAdb() {
        init_adb(deviceConnection, showAdbConnected, () => {
            document.getElementById('status-message').className = 'error';
            document.getElementById('status-message').textContent =
                'adb connection failed.';
            document.getElementById('status-message').style.visibility = 'visible';
            for (const [_, button] of Object.entries(buttons)) {
                if (button.adb) {
                    button.disabled = true;
                }
            }
        });
    }

    function showAdbConnected() {
        // Screen changed messages are not reported until after boot has completed.
        // Certain default adb buttons change screen state, so wait for boot
        // completion before enabling these buttons.
        document.getElementById('status-message').className = 'connected';
        document.getElementById('status-message').textContent =
            'adb connection established successfully.';
        setTimeout(() => {
            document.getElementById('status-message').style.visibility = 'hidden';
        }, 5000);
        for (const [_, button] of Object.entries(buttons)) {
            if (button.adb) {
                button.disabled = false;
            }
        }
    }

    /***********************************************************************************/
    /* UI event handlers */

    function
    onDeviceDisplayLoaded() {
        clearInterval(animateDeviceStatusMessage);
        document.getElementById('status-message').textContent =
            'Awaiting bootup and adb connection. Please wait...';
        resizeDeviceDisplays();

        let deviceDisplayList = document.getElementsByClassName('device-display');
        for (const deviceDisplay of deviceDisplayList) {
            deviceDisplay.style.visibility = 'visible';
        }

        // Enable the buttons after the screen is visible.
        for (const [key, button] of Object.entries(buttons)) {
            if (!button.adb) {
                button.disabled = false;
            }
        }
        // Start the adb connection if it is not already started.
        initializeAdb();
    }

    function onRotateButton(e) {
        // Attempt to init adb again, in case the initial connection failed.
        // This succeeds immediately if already connected.
        initializeAdb();
        if (e.type == 'mousedown') {
            adbShell(
                '/vendor/bin/cuttlefish_sensor_injection rotate ' +
                (currentRotation == 0 ? 'landscape' : 'portrait'))
        }
    }

    function onControlPanelButton(e) {
        if (e.type == 'mouseout' && e.which == 0) {
            // Ignore mouseout events if no mouse button is pressed.
            return;
        }
        deviceConnection.sendControlMessage(JSON.stringify({
            command: e.target.dataset.command,
            button_state: e.type == 'mousedown' ? 'down' : 'up',
        }));
    }

    function onKeyboardCaptureToggle(enabled) {
        if (enabled) {
            document.addEventListener('keydown', onKeyEvent);
            document.addEventListener('onkeyup', onKeyEvent);
        } else {
            document.removeEventListener('keydown', onKeyEvent);
            document.removeEventListener('onkeyup', onKeyEvent);
        }
    }

    function onKeyEvent(e) {
        e.preventDefault();
        deviceConnection.sendKeyEvent(e.code, e.type);
    }

    function startMouseTracking() {
        let mouseIsDown = false;
        let mouseCtx = {
            down: false,
            touchIdSlotMap: new Map(),
            touchSlots: [],
        };
        function onStartDrag(e) {
            e.preventDefault();

            // console.log("mousedown at " + e.pageX + " / " + e.pageY);
            mouseCtx.down = true;

            sendEventUpdate(mouseCtx, e);
        }

        function onEndDrag(e) {
            e.preventDefault();

            // console.log("mouseup at " + e.pageX + " / " + e.pageY);
            mouseCtx.down = false;

            sendEventUpdate(mouseCtx, e);
        }

        function onContinueDrag(e) {
            e.preventDefault();

            // console.log("mousemove at " + e.pageX + " / " + e.pageY + ", down=" +
            // mouseIsDown);
            if (mouseCtx.down) {
                sendEventUpdate(mouseCtx, e);
            }
        }

        let deviceDisplayList = document.getElementsByClassName('device-display');
        if (window.PointerEvent) {
            for (const deviceDisplay of deviceDisplayList) {
                deviceDisplay.addEventListener('pointerdown', onStartDrag);
                deviceDisplay.addEventListener('pointermove', onContinueDrag);
                deviceDisplay.addEventListener('pointerup', onEndDrag);
            }
        } else if (window.TouchEvent) {
            for (const deviceDisplay of deviceDisplayList) {
                deviceDisplay.addEventListener('touchstart', onStartDrag);
                deviceDisplay.addEventListener('touchmove', onContinueDrag);
                deviceDisplay.addEventListener('touchend', onEndDrag);
            }
        } else if (window.MouseEvent) {
            for (const deviceDisplay of deviceDisplayList) {
                deviceDisplay.addEventListener('mousedown', onStartDrag);
                deviceDisplay.addEventListener('mousemove', onContinueDrag);
                deviceDisplay.addEventListener('mouseup', onEndDrag);
            }
        }
    }

    function sendEventUpdate(ctx, e) {
        let eventType = e.type.substring(0, 5);

        // The <video> element:
        const deviceDisplay = e.target;

        // Before the first video frame arrives there is no way to know width and
        // height of the device's screen, so turn every click into a click at 0x0.
        // A click at that position is not more dangerous than anywhere else since
        // the user is clicking blind anyways.
        const videoWidth = deviceDisplay.videoWidth ? deviceDisplay.videoWidth : 1;
        const videoHeight =
            deviceDisplay.videoHeight ? deviceDisplay.videoHeight : 1;
        const elementWidth =
            deviceDisplay.offsetWidth ? deviceDisplay.offsetWidth : 1;
        const elementHeight =
            deviceDisplay.offsetHeight ? deviceDisplay.offsetHeight : 1;

        // vh*ew > eh*vw? then scale h instead of w
        const scaleHeight = videoHeight * elementWidth > videoWidth * elementHeight;
        let elementScaling = 0, videoScaling = 0;
        if (scaleHeight) {
            elementScaling = elementHeight;
            videoScaling = videoHeight;
        } else {
            elementScaling = elementWidth;
            videoScaling = videoWidth;
        }

        // The screen uses the 'object-fit: cover' property in order to completely
        // fill the element while maintaining the screen content's aspect ratio.
        // Therefore:
        // - If vh*ew > eh*vw, w is scaled so that content width == element width
        // - Otherwise,        h is scaled so that content height == element height
        const scaleWidth = videoHeight * elementWidth > videoWidth * elementHeight;

        // Convert to coordinates relative to the video by scaling.
        // (This matches the scaling used by 'object-fit: cover'.)
        //
        // This scaling is needed to translate from the in-browser x/y to the
        // on-device x/y.
        //   - When the device screen has not been resized, this is simple: scale
        //     the coordinates based on the ratio between the input video size and
        //     the in-browser size.
        //   - When the device screen has been resized, this scaling is still needed
        //     even though the in-browser size and device size are identical. This
        //     is due to the way WindowManager handles a resized screen, resized via
        //     `adb shell wm size`:
        //       - The ABS_X and ABS_Y max values of the screen retain their
        //         original values equal to the value set when launching the device
        //         (which equals the video size here).
        //       - The sent ABS_X and ABS_Y values need to be scaled based on the
        //         ratio between the max size (video size) and in-browser size.
        const scaling =
            scaleWidth ? videoWidth / elementWidth : videoHeight / elementHeight;

        let xArr = [];
        let yArr = [];
        let idArr = [];
        let slotArr = [];

        if (eventType == 'mouse' || eventType == 'point') {
            xArr.push(e.offsetX);
            yArr.push(e.offsetY);

            let thisId = -1;
            if (eventType == 'point') {
                thisId = e.pointerId;
            }

            slotArr.push(0);
            idArr.push(thisId);
        } else if (eventType == 'touch') {
            // touchstart: list of touch points that became active
            // touchmove: list of touch points that changed
            // touchend: list of touch points that were removed
            let changes = e.changedTouches;
            let rect = e.target.getBoundingClientRect();
            for (let i = 0; i < changes.length; i++) {
                xArr.push(changes[i].pageX - rect.left);
                yArr.push(changes[i].pageY - rect.top);
                if (ctx.touchIdSlotMap.has(changes[i].identifier)) {
                    let slot = ctx.touchIdSlotMap.get(changes[i].identifier);

                    slotArr.push(slot);
                    if (e.type == 'touchstart') {
                        // error
                        console.error('touchstart when already have slot');
                        return;
                    } else if (e.type == 'touchmove') {
                        idArr.push(changes[i].identifier);
                    } else if (e.type == 'touchend') {
                        ctx.touchSlots[slot] = false;
                        ctx.touchIdSlotMap.delete(changes[i].identifier);
                        idArr.push(-1);
                    }
                } else {
                    if (e.type == 'touchstart') {
                        let slot = -1;
                        for (let j = 0; j < ctx.touchSlots.length; j++) {
                            if (!ctx.touchSlots[j]) {
                                slot = j;
                                break;
                            }
                        }
                        if (slot == -1) {
                            slot = ctx.touchSlots.length;
                            ctx.touchSlots.push(true);
                        }
                        slotArr.push(slot);
                        ctx.touchSlots[slot] = true;
                        ctx.touchIdSlotMap.set(changes[i].identifier, slot);
                        idArr.push(changes[i].identifier);
                    } else if (e.type == 'touchmove') {
                        // error
                        console.error('touchmove when no slot');
                        return;
                    } else if (e.type == 'touchend') {
                        // error
                        console.error('touchend when no slot');
                        return;
                    }
                }
            }
        }

        for (let i = 0; i < xArr.length; i++) {
            xArr[i] = xArr[i] * scaling;
            yArr[i] = yArr[i] * scaling;

            // Substract the offset produced by the difference in aspect ratio, if
            // any.
            if (scaleWidth) {
                // Width was scaled, leaving excess content height, so subtract from y.
                yArr[i] -= (elementHeight * scaling - videoHeight) / 2;
            } else {
                // Height was scaled, leaving excess content width, so subtract from x.
                xArr[i] -= (elementWidth * scaling - videoWidth) / 2;
            }

            xArr[i] = Math.trunc(xArr[i]);
            yArr[i] = Math.trunc(yArr[i]);
        }

        // NOTE: Rotation is handled automatically because the CSS rotation through
        // transforms also rotates the coordinates of events on the object.

        const display_label = deviceDisplay.id;

        deviceConnection.sendMultiTouch(
            {idArr, xArr, yArr, down: ctx.down, slotArr, display_label});
    }

    function onMicCaptureToggle(enabled) {
        deviceConnection.useMic(enabled);
    }

    function onCustomShellButton(shell_command, e) {
        // Attempt to init adb again, in case the initial connection failed.
        // This succeeds immediately if already connected.
        initializeAdb();
        if (e.type == 'mousedown') {
            adbShell(shell_command);
        }
    }


    return app;
}  // DeviceControlApp

