#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-or-later
# Build the app from a checkout with the Android dependencies already prepared.
set -eu
cd "$(dirname "$0")/../../.."
: "${ANDROID_HOME:?Set ANDROID_HOME to the SDK root}"
: "${JAVA_HOME:?Set JAVA_HOME to JDK 17}"
export GRADLE_USER_HOME="$PWD/build/android/gradle-home"
export PYTHONDONTWRITEBYTECODE=1
gradle -p platform/android --project-cache-dir "$PWD/build/android/cache" \
    --max-workers=5 assembleDebug "$@"
python3 platform/android/installer/check_apk.py build/android/app/outputs/apk/debug/Neo98-debug.apk
