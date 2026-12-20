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
# Noninteractive AVD. Fail on the app's actual crash and ANR records below,
# independently of the system dialog policy or activity restarting.
adb shell settings put global hide_error_dialogs 1
# Let the fresh device settle before translating the ARM code and shaders.
sleep 23
# Acknowledge the one-time Android navigation tip on the disposable AVD only.
adb shell settings put secure immersive_mode_confirmations confirmed
adb shell getprop ro.product.cpu.abilist
apk=out/AimLabTrainer-v3.20-Tide.apk
sha256sum "$apk"
adb install "$apk"
app=com.aimlab.trainer.surf
adb shell am start -W -n "$app/.RangeActivity"
# Query the top window before sending gameplay commands. Wait only for named
# emulator processes, never dismiss a game failure or change a physical device.
focused_game() {
    local front pos
    for attempt in {1..7}; do
        front="$(adb shell dumpsys window windows | grep 'mCurrentFocus=' || true)"
        if [[ -z "$front" ]]; then front="$(adb shell dumpsys window | grep 'mCurrentFocus=' || true)"; fi
        echo "Focus: $front"
        if [[ "$front" == *"$app/"* && "$front" != *"Not Responding"* ]]; then
            sleep 2
            adb exec-out screencap -p >smoke/foreground.png
            pos="$(python3 - <<'PY'
from PIL import Image
with Image.open('smoke/foreground.png') as image:
    mid, unit = image.width/2, image.height/720
    def resume_fill(dx):
        rgb = image.getpixel((round(mid+dx*unit),round(570*unit)))[:3]
        return max(abs(c-d) for c,d in zip(rgb,(255,99,86)))<14
    if resume_fill(-400) and resume_fill(-74):
        print(round(mid-215*unit), round(570*unit))
PY
)"
            if [[ -n "$pos" ]]; then
                echo "Resume from confirmed in-game pause"
                adb shell input tap $pos
                sleep 3
            fi
            return 0
        fi
        adb shell uiautomator dump /sdcard/loft-boot.xml >/dev/null 2>&1 || true
        adb exec-out cat /sdcard/loft-boot.xml >smoke/focus.xml 2>/dev/null || true
        pos="$(python3 - <<'PY'
import xml.etree.ElementTree as ET, re
try:
    root=ET.parse('smoke/focus.xml')
except ET.ParseError:
    raise SystemExit
texts={x.get('text','').replace("’","'"): x for x in root.iter('node')}
if any(name+" isn't responding" in texts for name in ("Pixel Launcher","System UI","Process system","Launcher3")) and 'Wait' in texts:
    x1,y1,x2,y2=map(int,re.findall(r'\d+', texts['Wait'].get('bounds')))
    print((x1+x2)//2,(y1+y2)//2)
PY
)"
        if [[ -n "$pos" ]]; then adb shell input tap $pos; fi
        sleep 3
    done
    adb exec-out screencap -p >smoke/not-focused.png
    return 1
}
wait_ready() {
    # ARM64 translation and SwiftShader can take more than four minutes to
    # present the first frame on a cold two-core runner. Keep the same checks
    # for a ready frame, the foreground activity and an uninterrupted PID.
    local app_pid current start=$SECONDS tick=0
    app_pid="$(adb shell pidof "$app" | tr -d '\r')"
    test -n "$app_pid"
    while (( SECONDS-start < 420 )); do
        if adb logcat -d --pid="$app_pid" -s AimLab:I | grep 'COURTYARD_READY'; then
            echo "Ready after $((SECONDS-start))s"
            sleep 3
            focused_game
            return
        fi
        current="$(adb shell pidof "$app" | tr -d '\r' || true)"
        if [[ "$current" != "$app_pid" ]]; then
            echo 'Android process changed before presenting a frame'
            break
        fi
        if (( tick++ % 10 == 0 )); then
            echo "Waiting for first Android frame after $((SECONDS-start))s"
            adb logcat -b events -d -s am_crash:I am_anr:I >smoke/process-errors.txt
            if grep -F "$app" smoke/process-errors.txt; then return 1; fi
        fi
        sleep 3
    done
    echo "No completed first frame after $((SECONDS-start))s"
    adb logcat -b crash -d >smoke/crash.txt
    adb logcat -d --pid="$app_pid" -s AimLab:I AndroidRuntime:E >smoke/readiness.txt || true
    adb exec-out screencap -p >smoke/readiness.png || true
    return 1
}
wait_ready
take() {
    adb exec-out screencap -p > "smoke/$1.png"
    adb shell pidof "$app"
    adb logcat -b crash -d >smoke/crash.txt
    adb logcat -b events -d -s am_crash:I am_anr:I >smoke/process-errors.txt
    if grep -F "$app" smoke/crash.txt smoke/process-errors.txt; then return 1; fi
}
take range
read -r w h < <(python3 -c 'import struct;print(*struct.unpack(">II",open("smoke/range.png","rb").read()[16:24]))')
echo "Frame $w x $h"
test "$w" -gt "$h"
# Use the release-specific route by default. EXTENDED=1 also supports the
# longer full wardrobe, layout drag and legacy-map test route below.
if [[ "${EXTENDED:-0}" == 0 ]]; then
    selected() {
        for retry in {1..6}; do
            sleep 2
            take "$1"
            if python3 - "$@" <<'PY'
import sys
from PIL import Image
name, x, y, color, origin = sys.argv[1:]
with Image.open('smoke/'+name+'.png') as im:
    scale = im.height/720
    px = round(int(x)*scale+(im.width/2 if origin=='mid' else 0))
    rgb = im.getpixel((px,round(int(y)*scale)))[:3]
    print(name, rgb)
    sys.exit(int(max(abs(a-b) for a,b in zip(rgb,bytes.fromhex(color)))>=20))
PY
            then return 0; fi
        done
        return 1
    }
    tap() { adb shell input tap "$1" "$2"; }
    armory() { tap "$((w*636/1000))" "$((h*913/1000))"; }
    tap "$((w*922/1000))" "$((h/4))"
    selected player 65 144 ffb154 left
    tap "$((130*h/720))" "$((408*h/720))"
    selected green 65 408 c3e983 left
    tap "$((w-110*h/720))" "$((h*53/720))"
    sleep 3
    tap "$((w-243*h/720))" "$((55*h/720))"
    sleep 3
    tap "$((w/2+331*h/720))" "$((231*h/720))"
    selected town 257 232 65f3da mid
    tap "$((w/2+180*h/720))" "$((550*h/720))"
    sleep 6
    take village
    tap "$((w*165/1000))" "$((h*246/1000))"
    sleep 4
    take flight1
    sleep 5
    take flight2
    python3 - <<'PY'
from PIL import Image,ImageChops
a,b=[Image.open('smoke/flight%d.png'%i).convert('RGB') for i in (1,2)]
w,h=a.size
diff=ImageChops.difference(a,b).crop((int(w*.2),int(h*.27),int(w*.8),int(h*.73)))
count=sum(diff.convert('L').histogram()[20:])
print('Free camera changed pixels',count)
assert count>60, 'Moving characters expected in a stationary view'
PY
    tap "$((w-105*h/720))" "$((55*h/720))"
    sleep 3
    armory
    selected start-loadout 320 248 65f3da mid
    for gear in 5 6 7; do
        y=$(((248+46*gear)*h/720))
        tap "$((w/2+337*h/720))" "$y"
        sleep 3
        tap "$((w*875/1000))" "$((h*679/1000))"
        sleep 3
        take "action-$gear"
        armory
        selected "selected-$gear" 320 "$((248+46*gear))" 65f3da mid
    done
    tap "$((w/2+337*h/720))" "$y"
    sleep 3
    adb shell input swipe "$((w*135/1000))" "$((h*762/1000))" "$((w*135/1000))" "$((h*528/1000))" 1950 &
    moving=$!
    sleep 1
    take run
    wait "$moving"
    x=$((w*808/1000))
    y=$((h*876/1000))
    tap "$x" "$y"
    sleep 3
    take low
    tap "$x" "$y"
    sleep 3
    adb shell "input tap $x $y; input tap $x $y"
    take slide-input
    sleep 3
    take back-up
    adb shell am force-stop "$app"
    adb shell am start -W -n "$app/.RangeActivity"
    wait_ready
    take restart
    armory
    selected saved-loadout 320 570 65f3da mid
    # Select the HD profile at both high-refresh caps using the real menu.
    # These checks verify the controls, not a physical panel's refresh rate.
    tap "$((w/2+366*h/720))" "$((119*h/720))"
    sleep 3
    tap "$((w-160*h/720))" "$((55*h/720))"
    selected quality-hd 223 206 65f3da mid
    tap "$((w/2+258*h/720))" "$((273*h/720))"
    selected rate-120 223 273 65f3da mid
    tap "$((w/2+370*h/720))" "$((273*h/720))"
    selected rate-144 334 273 65f3da mid
    tap "$((w/2+366*h/720))" "$((119*h/720))"
    sleep 3
    tap "$((w*839/1000))" "$((h/4))"
    sleep 3
    tap "$((w*875/1000))" "$((h*679/1000))"
    sleep 2
    tap "$((w*754/1000))" "$((h*698/1000))"
    sleep 1
    take reload
    sleep 6
    take reloaded
    tap "$((w-243*h/720))" "$((55*h/720))"
    sleep 3
    tap "$((w/2+152*h/720))" "$((300*h/720))"
    selected island-selected -130 300 65f3da mid
    tap "$((w/2+180*h/720))" "$((550*h/720))"
    sleep 10
    take tide
    tap "$((w*923/1000))" "$((h*431/1000))"
    sleep 4
    take optic
    tap "$((w*875/1000))" "$((h*679/1000))"
    sleep 3
    take island-shot
    # Release focus, restore the chase camera, turn to the beach, then
    # exercise both stick thresholds using Android input on the test AVD.
    tap "$((w*923/1000))" "$((h*431/1000))"
    sleep 3
    tap "$((w*839/1000))" "$((h/4))"
    sleep 3
    adb shell input swipe "$((w/2))" "$((h/2))" "$((w/2+485*h/720))" "$((h/2+24*h/720))" 600
    sleep 2
    take shore
    adb shell input swipe "$((w*135/1000))" "$((h*651/1000))" "$((w*135/1000))" "$((h*455/1000))" 22000 &
    swim=$!
    sleep 8
    take crossing
    sleep 9
    take backstroke
    wait "$swim"
    sleep 3
    adb shell input swipe "$((w*135/1000))" "$((h*719/1000))" "$((w*135/1000))" "$((h*703/1000))" 7300 &
    slow=$!
    sleep 5
    take slow-swim
    wait "$slow"
    sleep 4
    take afloat
    adb logcat -d -s AimLab:E AndroidRuntime:E >smoke/errors.txt
    if grep -E 'AimLab|com\.aimlab\.trainer\.surf' smoke/errors.txt; then exit 1; fi
    exit 0
fi
adb shell input tap "$((w*922/1000))" "$((h/4))"
sleep 3
take player
adb shell input tap "$((w*76/1000))" "$((h-70*h/720))"
sleep 3
take outfit
adb shell input tap "$((130*h/720))" "$((229*h/720))"
sleep 3
take skin
for look in 2 3 4 5; do
    adb shell input tap "$((130*h/720))" "$(((144+66*look)*h/720))"
    sleep 3
    take "look-$look"
done
adb shell input swipe "$((w*32/100))" "$((h/2))" "$((w*544/1000))" "$((h/2))" 680
sleep 3
take rotate
adb shell input tap "$((w-110*h/720))" "$((h*53/720))"
sleep 3
adb shell input tap "$((w*165/1000))" "$((h*246/1000))"
sleep 3
take detached
adb shell input tap "$((w-360*h/720))" "$((h*55/720))"
sleep 6
take fly
adb shell input swipe "$((w-118*h/720))" "$((h-262*h/720))" "$((w-118*h/720))" "$((h-262*h/720))" 1250
sleep 3
take rise
adb shell input tap "$((w-105*h/720))" "$((h*55/720))"
sleep 3
adb shell input tap "$((w*839/1000))" "$((h/4))"
sleep 3
take first-person
adb shell input tap "$((w-h*243/720))" "$((h*55/720))"
sleep 3
adb shell input tap "$((w/2+h*145/720))" "$((h*231/720))"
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
sleep 3
take after-tap
# Move the reticle off the first hit to see the mark on the target.
adb shell input tap "$((w*923/1000))" "$((h*431/1000))"
sleep 3
adb shell input swipe "$((w/2))" "$((h/2))" "$((w/2+h*23/720))" "$((h/2))" 400
sleep 3
take bulletmark
adb shell input tap "$((w*923/1000))" "$((h*431/1000))"
sleep 1
adb shell input tap "$((w-h*160/720))" "$((h*55/720))"
sleep 3
take options
adb shell input tap "$((w/2+h*211/720))" "$((h*575/720))"
sleep 3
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
sleep 3
take changed
adb shell am force-stop "$app"
adb shell am start -W -n "$app/.RangeActivity"
wait_ready
take reopened
# A tap at the saved position in the extended suite should score even after process death.
adb shell input tap "$((w*840/1000))" "$((h*540/1000))"
sleep 3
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
sleep 3
take modes
adb shell input tap "$((w/2-h*298/720))" "$((h*347/720))"
adb shell input tap "$((w/2+h*141/720))" "$((h*365/720))"
adb shell input tap "$((w/2+h*161/720))" "$((h*550/720))"
sleep 3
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
adb shell input tap "$((w/2+h*337/720))" "$((h*358/720))"
sleep 3
take sidearm
adb shell input swipe "$((w*135/1000))" "$((h*762/1000))" "$((w*30/1000))" "$((h*762/1000))" 1100
sleep 1
take left
adb shell input tap "$((w-h*243/720))" "$((h*55/720))"
sleep 3
adb shell input tap "$((w/2-h*65/720))" "$((h*230/720))"
adb shell input tap "$((w/2+h*152/720))" "$((h*550/720))"
sleep 6
take back-to-yard
adb shell input tap "$((w-h*243/720))" "$((h*55/720))"
sleep 2
adb shell input tap "$((w/2+h*330/720))" "$((h*230/720))"
adb shell input tap "$((w/2-h*305/720))" "$((h*551/720))"
adb shell input tap "$((w/2-h*51/720))" "$((h*365/720))"
sleep 3
take bay-selected
adb shell input tap "$((w/2+h*152/720))" "$((h*550/720))"
sleep 7
take bay
for gear in 3 4; do
    adb shell input tap "$((w*636/1000))" "$((h*913/1000))"
    sleep 3
    take "gear-menu-$gear"
    adb shell input tap "$((w/2+h*362/720))" "$((h*(248+46*gear)/720))"
    sleep 3
    adb shell input tap "$fx_x" "$fx_y"
    sleep 1
    take "bay-gear-$gear"
done
adb shell input swipe "$((w*135/1000))" "$((h*762/1000))" "$((w*135/1000))" "$((h*583/1000))" 1850 &
move_pid=$!
sleep .7
take bay-running
wait "$move_pid"
adb shell input tap "$((w*922/1000))" "$((h/4))"
sleep 3
take bay-wardrobe
adb shell input tap "$((w-110*h/720))" "$((h*53/720))"
sleep 2
adb shell input tap "$((w-h*243/720))" "$((h*55/720))"
sleep 3
take bay-modes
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
    check(capture,65,232,'65f3da',True)
for capture in ('bay-selected','bay-modes'):
    check(capture,257,232,'65f3da',True)
check('gear-menu-4',324,386,'65f3da',True)
check('bay-wardrobe',65,474,'ef8efd')
PY
adb logcat -d -s AimLab:E AndroidRuntime:E >smoke/errors.txt
if grep -E 'AimLab|com\.aimlab\.trainer\.surf' smoke/errors.txt; then exit 1; fi
