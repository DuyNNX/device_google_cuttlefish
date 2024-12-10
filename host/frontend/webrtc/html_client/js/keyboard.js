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

'use strict';

function processButton(buttonName, keyCode, dc, isToggleButton) {
  let toggle = false;
  function onMouseDown(evt) {
    if (isToggleButton) {
      toggle = !toggle;
      if (toggle) dc.sendKeyEvent(keyCode, "keydown");
      else dc.sendKeyEvent(keyCode, "keyup");
      this.classList.toggle('active');
    } else {
      dc.sendKeyEvent(keyCode, "keydown");
    }
  }

  function onMouseUp(evt) {
    if (!isToggleButton) {
      dc.sendKeyEvent(keyCode, "keyup");
    }
  }
  let button = document.getElementById(buttonName);
  button.style.display = "";
  button.disabled = false;
  button.addEventListener('mousedown', onMouseDown);
  button.addEventListener('mouseup', onMouseUp);
}

function enableKeyboardRewriteButton(dc) {
  processButton("shift-button", "ShiftLeft", dc, true);
  processButton("ctrl-button", "CtrlLeft", dc, true);
  processButton("alt-button", "AltLeft", dc, true);
  processButton("tab-button", "Tab", dc, false);
}
