#!/usr/bin/env bash
# Build the project's offline audio packager with the Apache-2.0 Android apksig library.
set -euo pipefail
kit=out/mix-kit
mkdir -p "$kit"
url=https://dl.google.com/dl/android/maven2/com/android/tools/build/apksig/8.7.3/apksig-8.7.3.jar
curl -fLsS --retry 3 --max-time 60 "$url" -o "$kit/apksig.jar"
printf '%s\n' 'Android apksig 8.7.3, The Android Open Source Project. Licensed under the Apache License, Version 2.0.' "$url" > "$kit/NOTICE.txt"
cp /usr/share/common-licenses/Apache-2.0 "$kit/LICENSE.txt"
cp mix_assets.py "$kit/"
javac -encoding UTF-8 --release 17 -cp "$kit/apksig.jar" -d "$kit" StudioSign.java
cp "$1" "$kit/studio-unsigned.apk"
(cd "$kit" && sha256sum *.jar *.class *.py studio-unsigned.apk >checksums.txt)
