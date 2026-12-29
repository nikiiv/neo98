#!/system/bin/sh
# SPDX-License-Identifier: GPL-2.0-or-later
# Run via adb shell -T sh on a ready S9 (2960x1848), menu closed.
# Save states > Load N in the private lab. Use an occupied slot.
# adb shell -T sh -s 1 < platform/android/replay_capture.sh
set -e
slot=${1:-1}
case "$slot" in [1-9]|10) ;; *) echo "Expected slot 1–10" >&2; exit 1 ;; esac
a=org.neo98.android
old=$(pidof $a)
test "$(getprop ro.product.model)" = SM-X910
run-as "$a" sh -c 'test -f files/state-lab/runtime.layout'
dumpsys window | grep mCurrentFocus | grep -q MachineActivity
input keyevent BACK
sleep .65
test "$(pidof $a)" = "$old"
dumpsys window | grep mCurrentFocus | grep -q MachineActivity
input tap 1875 464
sleep .45
input tap 1360 "$((592 + (slot - 1) * 75))"
for j in $(seq 1 50); do
  sleep .25
  pid=$(pidof $a || true)
  if [ -n "$pid" ] && [ "$pid" != "$old" ]; then break; fi
done
test -n "$pid"; test "$pid" != "$old"
echo PID=$pid
sleep .55
layer=$(dumpsys SurfaceFlinger --list |grep -o "org.neo98.android/org.neo98.android.MachineActivity\$_${pid}#[0-9]*" |head -1)
test -n "$layer"
echo "$layer"
for i in $(seq 1 23); do
   cat /proc/uptime
   dumpsys SurfaceFlinger --latency "$layer"
   cat /sys/class/kgsl/kgsl-3d0/gpubusy
   cat /sys/devices/system/cpu/cpu*/cpufreq/scaling_cur_freq
   run-as $a sh -c "cat /proc/$pid/task/*/stat; grep VmRSS /proc/$pid/status"
   sleep .60
done
test "$(pidof $a)" = "$pid"
dumpsys thermalservice |grep 'Thermal Status'
dumpsys battery | grep '^  temperature:'
