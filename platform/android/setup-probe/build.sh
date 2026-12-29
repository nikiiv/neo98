#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-or-later
# Local experiment only. Keep the APK and signing material in ignored build output.
set -eu
src=$(cd "$(dirname "$0")" && pwd)
: "${ANDROID_HOME:?Set ANDROID_HOME to the SDK root}"
: "${JAVA_HOME:?Set JAVA_HOME to JDK 17}"
export PATH="$JAVA_HOME/bin:$ANDROID_HOME/build-tools/36.0.0:$PATH"
jar="$ANDROID_HOME/platforms/android-36/android.jar"
cd "$src/../../../build/android/probe"
mkdir -p classes
# Use the Android API surface for java.* too, including java.nio.file.Files.
javac -source 8 -target 8 -bootclasspath "$ANDROID_HOME/build-tools/36.0.0/core-lambda-stubs.jar:$jar" \
    -d classes "$src/BootProbe.java"
d8 --min-api 36 --lib "$jar" --output . classes/org/neo98/android/setupcheck/*.class
aapt2 link -I "$jar" --manifest "$src/AndroidManifest.xml" -A assets -o shell.apk
zip -q -0 shell.apk classes.dex lib/arm64-v8a/*.so
zipalign -f -P 16 4 shell.apk aligned.apk
if ! test -f test.jks; then
    keytool -genkeypair -alias probe -keyalg RSA -keysize 2048 -validity 120 \
        -keystore test.jks -storepass android -keypass android -dname CN=Probe
fi
apksigner sign --ks test.jks --ks-pass pass:android --out test.apk aligned.apk
apksigner verify test.apk
du -h test.apk
