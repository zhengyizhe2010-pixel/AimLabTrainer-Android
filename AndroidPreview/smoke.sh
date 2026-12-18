#!/usr/bin/env bash
# CI-only, fresh Android virtual device. Never touch a connected user's phone.
set -eu -o pipefail
cd "$(dirname "$0")"
mkdir -p smoke
sdk="${ANDROID_HOME:?}"
export PATH="$sdk/platform-tools:$sdk/emulator:$sdk/cmdline-tools/latest/bin:$PATH"
img="system-images;android-35;google_apis;x86_64"
sdkmanager "platform-tools" "emulator" "$img" >/dev/null
echo no | avdmanager create avd -n loft_preview_ci -k "$img" --device pixel_6 --force
export ANDROID_SERIAL=emulator-5580
emulator -avd loft_preview_ci -port 5580 -no-window -no-audio -no-snapshot -no-boot-anim \
    -gpu swiftshader_indirect -no-metrics -cores 2 -memory 3072 >smoke/emulator.log 2>&1 &
pid=$!
trap 'kill "$pid" 2>/dev/null || true' EXIT
timeout 230 bash -c 'until [[ "$(adb shell getprop sys.boot_completed 2>/dev/null | tr -d "\r")" == 1 ]]; do sleep 3; done'
adb shell input keyevent 82
adb shell settings put system screen_off_timeout 180000
adb shell wm size 720x1560
adb shell wm density 300
adb shell getprop ro.product.cpu.abilist
apk=out/AimLabTrainer-v2.0-Preview.apk
sha256sum "$apk"
adb install "$apk"
app=com.aimlab.trainer.preview
adb shell am start -W -n "$app/.RangeActivity"
sleep 7
take() {
    adb exec-out screencap -p > "smoke/$1.png"
    adb shell pidof "$app"
    adb logcat -b crash -d >smoke/crash.txt
    ! grep -q "$app" smoke/crash.txt
}
take range
read -r w h < <(python3 -c 'import struct;print(*struct.unpack(">II",open("smoke/range.png","rb").read()[16:24]))')
echo "Frame $w x $h"
test "$w" -gt "$h"
adb shell input tap "$((w*875/1000))" "$((h*679/1000))"
sleep 2
take after-tap
adb shell input tap "$((w-h*160/720))" "$((h*55/720))"
sleep 2
take options
adb shell input tap "$((w/2+h*211/720))" "$((h*575/720))"
sleep 2
take editor
adb shell input swipe "$((w*875/1000))" "$((h*679/1000))" "$((w*840/1000))" "$((h*540/1000))" 600
sleep 1
adb shell input tap "$((w/2+h*385/720))" "$((h*55/720))"
sleep 2
take changed
adb shell am force-stop "$app"
adb shell am start -W -n "$app/.RangeActivity"
sleep 5
take reopened
adb logcat -d -s AimLab:E AndroidRuntime:E >smoke/errors.txt
if grep -E 'AimLab|FATAL EXCEPTION' smoke/errors.txt; then exit 1; fi
