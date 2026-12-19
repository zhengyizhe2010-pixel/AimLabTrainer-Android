#!/usr/bin/env bash
# CI-only, fresh Android virtual device. Never touch a connected user's phone.
set -eu -o pipefail
cd "$(dirname "$0")"
mkdir -p smoke
sdk="${ANDROID_HOME:?}"
export PATH="$sdk/platform-tools:$sdk/emulator:$sdk/cmdline-tools/latest/bin:$PATH"
img="system-images;android-35;google_apis;x86_64"
sdkmanager "platform-tools" "emulator" "$img" >/dev/null
export ANDROID_USER_HOME="${RUNNER_TEMP:-/tmp}/loft-android"
export ANDROID_EMULATOR_HOME="$ANDROID_USER_HOME"
export ANDROID_AVD_HOME="$ANDROID_USER_HOME/avd"
unset ANDROID_SDK_HOME
mkdir -p "$ANDROID_AVD_HOME"
avd="$ANDROID_AVD_HOME/loft_preview_ci.avd"
avdmanager create avd -n loft_preview_ci -k "$img" --device pixel_6 --force --path "$avd" <<< no
test -s "$avd/config.ini"
# Set the physical display before boot. Resizing a phone-sized frame buffer
# during first-run setup can stall the software compositor on a 2-core VM.
sed -i -E '/^hw\.lcd\.(width|height|density)[[:space:]]*=/d' "$avd/config.ini"
printf '\nhw.lcd.width=600\nhw.lcd.height=1300\nhw.lcd.density=250\n' >> "$avd/config.ini"
# SDK distributions disagree about where to put the small AVD locator.
printf 'avd.ini.encoding=UTF-8\npath=%s\ntarget=android-35\n' "$avd" > "$ANDROID_AVD_HOME/loft_preview_ci.ini"
emulator -list-avds | tee smoke/installed.txt
grep -Fx loft_preview_ci smoke/installed.txt
adb start-server
export ANDROID_SERIAL=emulator-5580
emulator -avd loft_preview_ci -port 5580 -no-window -no-audio -no-snapshot -no-boot-anim \
    -gpu swiftshader -no-metrics -cores 2 -memory 3072 >smoke/emulator.log 2>&1 &
pid=$!
trap 'kill "$pid" 2>/dev/null || true' EXIT
limit=$((SECONDS+210))
until [[ "$(adb shell getprop sys.boot_completed 2>/dev/null | tr -d "\r")" == 1 ]]; do
    if ! kill -0 "$pid" 2>/dev/null || (( SECONDS >= limit )); then
        tail -n 60 smoke/emulator.log
        exit 1
    fi
    sleep 3
done
adb shell input keyevent 82
adb shell settings put system screen_off_timeout 180000
adb shell wm size
adb shell settings put global window_animation_scale 0
adb shell settings put global transition_animation_scale 0
adb shell settings put global animator_duration_scale 0
# Let the fresh device settle before translating the ARM code and shaders.
sleep 23
# Acknowledge the one-time Android navigation tip on the disposable AVD only.
adb shell settings put secure immersive_mode_confirmations confirmed
adb shell getprop ro.product.cpu.abilist
apk=out/AimLabTrainer-v2.40-Studio.apk
sha256sum "$apk"
adb install "$apk"
app=com.aimlab.trainer.studio
adb shell am start -W -n "$app/.RangeActivity"
wait_ready() {
    local app_pid
    app_pid=$(adb shell pidof "$app" | tr -d '\r')
    test -n "$app_pid"
    for k in {1..72}; do
        if adb logcat -d --pid="$app_pid" -s AimLab:I | grep 'COURTYARD_READY'; then sleep 3; return 0; fi
        adb shell pidof "$app" > /dev/null || return 1
        sleep 3
    done
    adb logcat -b crash -d >smoke/crash.txt
    return 1
}
wait_ready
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
adb shell input tap "$((w*922/1000))" "$((h/4))"
sleep 4
take player
adb shell input tap "$((w*76/1000))" "$((h-70*h/720))"
sleep 4
take outfit
adb shell input tap "$((130*h/720))" "$((229*h/720))"
sleep 4
take skin
for look in 2 3 4 5; do
    adb shell input tap "$((130*h/720))" "$(((144+66*look)*h/720))"
    sleep 3
    take "look-$look"
done
adb shell input swipe "$((w*32/100))" "$((h/2))" "$((w*544/1000))" "$((h/2))" 680
sleep 4
take rotate
adb shell input tap "$((w-110*h/720))" "$((h*53/720))"
sleep 4
adb shell input tap "$((w*165/1000))" "$((h*246/1000))"
sleep 4
take detached
adb shell input tap "$((w-360*h/720))" "$((h*55/720))"
sleep 6
take fly
adb shell input swipe "$((w-118*h/720))" "$((h-262*h/720))" "$((w-118*h/720))" "$((h-262*h/720))" 1250
sleep 3
take rise
adb shell input tap "$((w-105*h/720))" "$((h*55/720))"
sleep 4
adb shell input tap "$((w*839/1000))" "$((h/4))"
sleep 4
take first-person
adb shell input tap "$((w-h*243/720))" "$((h*55/720))"
sleep 4
adb shell input tap "$((w/2+h*279/720))" "$((h*231/720))"
sleep 3
take indoor-selected
adb shell input tap "$((w/2+h*180/720))" "$((h*553/720))"
sleep 6
take indoor
adb shell input tap "$((w*74/1000))" "$((h*246/1000))"
sleep 6
take ak-studio
adb shell input tap "$((w*839/1000))" "$((h/4))"
sleep 1
adb shell input tap "$((w*875/1000))" "$((h*679/1000))"
sleep 4
take after-tap
# Move the reticle off the first hit to see the mark on the target.
adb shell input tap "$((w*923/1000))" "$((h*431/1000))"
sleep 4
adb shell input swipe "$((w/2))" "$((h/2))" "$((w/2+h*23/720))" "$((h/2))" 400
sleep 4
take bulletmark
adb shell input tap "$((w*923/1000))" "$((h*431/1000))"
sleep 1
adb shell input tap "$((w-h*160/720))" "$((h*55/720))"
sleep 4
take options
adb shell input tap "$((w/2+h*211/720))" "$((h*575/720))"
sleep 4
# Some system images ignore the setting above and show the navigation
# tutorial on the second screen. Only dismiss the visible Android "Got it".
adb shell uiautomator dump /sdcard/loft-nav.xml >/dev/null 2>&1 || true
if adb exec-out cat /sdcard/loft-nav.xml 2>/dev/null | grep -F 'text="Got it"' >/dev/null; then
    adb shell input tap "$((w/2+h*358/720))" "$((h*355/720))"
    sleep 2
fi
take editor
adb shell input swipe "$((w*875/1000))" "$((h*679/1000))" "$((w*840/1000))" "$((h*540/1000))" 600
sleep 1
take dragged
adb shell input tap "$((w/2+h*385/720))" "$((h*55/720))"
sleep 4
take changed
adb shell am force-stop "$app"
adb shell am start -W -n "$app/.RangeActivity"
wait_ready
take reopened
# A tap at the saved position should score even after process death.
adb shell input tap "$((w*840/1000))" "$((h*540/1000))"
sleep 4
take second-hit
# Exercise the complete visual effects path including overlapping shots.
fx_x=$((w*840/1000))
fx_y=$((h*540/1000))
adb shell input swipe "$fx_x" "$fx_y" "$fx_x" "$fx_y" 5600 &
hold=$!
sleep .56
take burst
sleep .18
take effects
wait "$hold"
sleep 1
adb shell input tap "$((w-h*243/720))" "$((h*55/720))"
sleep 4
take modes
adb shell input tap "$((w/2-h*298/720))" "$((h*347/720))"
adb shell input tap "$((w/2+h*141/720))" "$((h*365/720))"
adb shell input tap "$((w/2+h*161/720))" "$((h*550/720))"
sleep 4
take moving
sleep 1
take later
# Move right on the default joystick and choose the P9 via the bottom bar.
adb shell input swipe "$((w*135/1000))" "$((h*762/1000))" "$((w*240/1000))" "$((h*762/1000))" 1100
sleep 1
take right
adb shell input tap "$((w*636/1000))" "$((h*913/1000))"
sleep 1
take loadout
adb shell input tap "$((w/2+h*291/720))" "$((h*555/720))"
sleep 4
take sidearm
adb shell input swipe "$((w*135/1000))" "$((h*762/1000))" "$((w*30/1000))" "$((h*762/1000))" 1100
sleep 1
take left
adb shell input tap "$((w-h*243/720))" "$((h*55/720))"
sleep 4
adb shell input tap "$((w/2-h*10/720))" "$((h*230/720))"
adb shell input tap "$((w/2+h*152/720))" "$((h*550/720))"
sleep 6
take back-to-yard
# Inspect the selected-state fills in the actual captures. A system dialog
# swallowing taps must fail the smoke test even if the activity stays alive.
python3 - <<'PY'
from PIL import Image
def check(name, x, y, rgb, centered=False):
    with Image.open('smoke/'+name+'.png') as image:
        scale = image.height / 720
        px = round((image.width/2 if centered else 0)+x*scale)
        color = image.getpixel((px,round(y*scale)))[:3]
        print(name, color)
        assert max(abs(a-b) for a,b in zip(color,bytes.fromhex(rgb))) < 20, name
for i,accent in enumerate(('ffb154','68f4e2','66c9ff','ff8858','c3e983','ef8efd')):
    check(('outfit','skin','look-2','look-3','look-4','look-5')[i],65,144+i*66,accent)
for capture in ('indoor-selected','modes'):
    check(capture,162,232,'65f3da',True)
PY
adb logcat -d -s AimLab:E AndroidRuntime:E >smoke/errors.txt
if grep -E 'AimLab|FATAL EXCEPTION' smoke/errors.txt; then exit 1; fi
