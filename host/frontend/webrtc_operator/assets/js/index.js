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

class DeviceListApp {
  #url;
  #selectDeviceCb;

  constructor({url, selectDeviceCb}) {
    this.#url = url;
    this.#selectDeviceCb = selectDeviceCb;
  }

  start() {
    // Get any devices that are already connected
    this.#UpdateDeviceList();

    // Update the list at the user's request
    document.getElementById('refresh-list')
        .addEventListener('click', evt => this.#UpdateDeviceList());
  }

  async #UpdateDeviceList() {
    try {
      const device_ids = await fetch(this.#url, {
        method: 'GET',
        cache: 'no-cache',
        redirect: 'follow',
      });
      this.#ShowNewDeviceList(await device_ids.json());
    } catch (e) {
      console.error('Error getting list of device ids: ', e);
    }
  }

  #ShowNewDeviceList(device_ids) {
    let ul = document.getElementById('device-list');
    ul.innerHTML = '';
    let count = 1;
    let device_to_button_map = {};
    for (const dev_id of device_ids) {
      const button_id = 'connect_' + count++;
      ul.innerHTML +=
          ('<li class="device_entry" title="Connect to ' + dev_id +
           '"><div><span>' + dev_id + '</span><button id="' + button_id +
           '" >Connect</button></div></li>');
      device_to_button_map[dev_id] = button_id;
    }

    for (const [dev_id, button_id] of Object.entries(device_to_button_map)) {
      let button = document.getElementById(button_id);
      button.addEventListener('click', evt => {
        this.#selectDeviceCb(dev_id);
      });
    }
  }
}  // DeviceListApp

let listDevicesUrl = '/devices';
let selectDeviceCb = deviceId => {
  return new Promise((resolve, reject) => {
    let client = window.open(`client.html?deviceId=${deviceId}`, deviceId);
    client.addEventListener('load', evt => {
      console.log('loaded');
      resolve();
    });
  });
};
let deviceListApp =
    new DeviceListApp({url: listDevicesUrl, selectDeviceCb});
deviceListApp.start();
