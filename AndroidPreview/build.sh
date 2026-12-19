#!/usr/bin/env bash
# Run from a Linux host with JDK 17, SDK platform 35, build tools 35+ and NDK r28+.
set -eu -o pipefail
cd "$(dirname "$0")"
sdk="${ANDROID_HOME:-${ANDROID_SDK_ROOT:?Install the Android SDK}}"
ndk="${ANDROID_NDK_ROOT:-$(find "$sdk/ndk" -mindepth 1 -maxdepth 1 -type d | sort -V | tail -1)}"
bt=$(find "$sdk/build-tools" -mindepth 1 -maxdepth 1 -type d | sort -V | tail -1)
android="$sdk/platforms/android-35/android.jar"
cxx="$ndk/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android26-clang++"
test -f "$android" && test -x "$cxx" && test -x "$bt/aapt2" || { echo "SDK 35, build tools or Linux NDK missing"; exit 1; }
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
mkdir -p "$d/classes" "$d/lib/arm64-v8a" out
python3 prepare.py "$d"
python3 materials.py "$d"
"$cxx" -std=c++17 -O3 -fPIC -fvisibility=hidden -static-libstdc++ -shared -Wall -Wextra \
    -Wl,--no-undefined,-z,max-page-size=16384 -Wl,-soname,libloft.so -Wl,--strip-all \
    -I../UE5/AimLabUE/Source/AimLabUE Bridge.cpp -lGLESv3 -landroid -llog -o "$d/lib/arm64-v8a/libloft.so"
javac -encoding UTF-8 -source 8 -target 8 -classpath "$android" -d "$d/classes" RangeActivity.java "$d/Glyphs.java"
jar cf "$d/input.jar" -C "$d/classes" .
"$bt/d8" --release --min-api 26 --lib "$android" --output "$d" "$d/input.jar"
"$bt/aapt2" compile --dir res -o "$d/res.zip"
"$bt/aapt2" link -o "$d/game.apk" -I "$android" --manifest AndroidManifest.xml -A "$d/assets" -0 wav "$d/res.zip"
(cd "$d"; zip -q game.apk classes.dex lib/arm64-v8a/libloft.so)
"$bt/zipalign" -P 16 -f 4 "$d/game.apk" "$d/aligned.apk"
# Test identity only. A persistent private key can be supplied on a trusted host.
if [[ -z "${LOFT_KEYSTORE:-}" ]]; then
    export LOFT_STORE_PASS=android
    LOFT_KEYSTORE="$d/preview.jks"
    keytool -genkeypair -keystore "$LOFT_KEYSTORE" -alias preview -keyalg RSA -keysize 2048 \
        -validity 10000 -storepass:env LOFT_STORE_PASS -keypass:env LOFT_STORE_PASS -dname "CN=AimLab Android Preview"
fi
apk="out/AimLabTrainer-v2.40-Studio.apk"
if [[ "${STUDIO_KIT:-0}" = 1 ]]; then
    bash studio_kit.sh "$d/aligned.apk"
    python3 mix_assets.py "$d/aligned.apk" "$d/assets" "$d/sound.apk"
    java -cp "out/mix-kit:out/mix-kit/apksig.jar" StudioSign "$d/sound.apk" "$apk" "$LOFT_KEYSTORE"
else
    "$bt/apksigner" sign --ks "$LOFT_KEYSTORE" --ks-pass env:LOFT_STORE_PASS --key-pass env:LOFT_STORE_PASS --out "$apk" "$d/aligned.apk"
fi
"$bt/apksigner" verify --verbose --print-certs "$apk"
"$bt/zipalign" -c -P 16 4 "$apk"
"$bt/aapt2" dump badging "$apk" > "$d/manifest.txt"
grep -F "package: name='com.aimlab.trainer.studio' versionCode='240' versionName='2.40'" "$d/manifest.txt"
grep -F "launchable-activity: name='com.aimlab.trainer.studio.RangeActivity'" "$d/manifest.txt"
unzip -tq "$apk"
sha256sum "$apk"
