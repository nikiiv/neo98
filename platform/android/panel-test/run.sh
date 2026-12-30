#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0-or-later
# Run from the checkout root. Install only the disposable UI fixture.
set -euo pipefail
: "${ANDROID_SERIAL:?Select an API 36 emulator}"
[[ "$ANDROID_SERIAL" == emulator-* ]] || { echo "Expected an emulator serial" >&2; exit 1; }
[[ "$(adb shell getprop ro.build.version.sdk)" == 36 ]]
out=build/android/panel-test
package=org.neo98.android.paneltest
mkdir -p "$out/results"
adb install -r --no-incremental "$out/app/outputs/apk/debug/PanelTest-debug.apk"
adb shell am instrument -w "$package/org.neo98.android.PanelTest" | tee "$out/results/panel.log"
grep -Fxq 'INSTRUMENTATION_RESULT: result=PANEL PASS' "$out/results/panel.log"
grep -Fxq 'INSTRUMENTATION_CODE: -1' "$out/results/panel.log"
for page in Operations Input Drives Gaming System Scrolled Adjust Slots Confirm; do
    adb exec-out run-as "$package" cat "files/$page.png" > "$out/results/$page.png"
    test -s "$out/results/$page.png"
done
