#!/bin/sh
# Builds the Android APK. Usage: android/build-apk.sh <inotia4.apk> <output.apk> [abi...]
#
#   ANDROID_SDK  with build-tools and platforms (default $ANDROID_HOME)
#   ANDROID_NDK  r26 or newer
#   BUILD        work directory (default build/android)
#   KEYSTORE     signing key, made on the first run (default $BUILD/offline.keystore). Keep it:
#                Android installs an update only when it is signed with the same key.
#   VERSION_CODE, VERSION_NAME
#   PACKAGE      another package name, for tests: an app of its own beside the game, without updates
#   APP_NAME     its name on the phone, instead of game-name.txt
#   SAVE_ZIP     what the folder "save" holds at its first start
#   UPDATE_URL   where the update button looks, instead of android/res/values/strings.xml
#
# 64-bit only: the structures of the decompiled code have 64-bit pointers.
#
# The game data and the icon come from your own inotia4.apk. They belong to Com2uS: do not
# publish the APK this makes.
set -eu
SRC=$(cd "$(dirname "$0")/.." && pwd)
GAME_APK=$(realpath "$1")
OUT=$(realpath -m "$2")
shift 2
[ $# -gt 0 ] || set -- arm64-v8a x86_64
SDK=${ANDROID_SDK:-${ANDROID_HOME:?set ANDROID_SDK}}
NDK=${ANDROID_NDK:?set ANDROID_NDK}
BUILD=${BUILD:-$SRC/build/android}
KEYSTORE=${KEYSTORE:-$BUILD/offline.keystore}
TOOLS=$(ls -d "$SDK"/build-tools/* | sort -V | tail -1)
PLATFORM=$(ls -d "$SDK"/platforms/android-* | sort -V | tail -1)/android.jar
mkdir -p "$BUILD"
STAGE=$BUILD/stage
rm -rf "$STAGE"
mkdir -p "$STAGE/lib" "$STAGE/assets" "$STAGE/res" "$STAGE/classes"

# --- native code: one libmain.so per ABI, SDL inside
for ABI in "$@"; do
    cmake -S "$SRC" -B "$BUILD/$ABI" -G Ninja \
        -DCMAKE_TOOLCHAIN_FILE="$NDK/build/cmake/android.toolchain.cmake" \
        -DANDROID_ABI="$ABI" -DANDROID_PLATFORM=android-21 -DANDROID_STL=c++_static \
        -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF -DINOTIA_FETCH_SDL2=ON
    cmake --build "$BUILD/$ABI" --target main
    mkdir -p "$STAGE/lib/$ABI"
    "$NDK"/toolchains/llvm/prebuilt/*/bin/llvm-strip -o "$STAGE/lib/$ABI/libmain.so" "$BUILD/$ABI/libmain.so"
done
SDL_JAVA=$BUILD/$1/_deps/sdl2-src/android-project/app/src/main/java

# --- game data, in the form that the PC version reads
if [ ! -x "$BUILD/assetx/assetx" ]; then
    cmake -S "$SRC/tools/assetx" -B "$BUILD/assetx" -DCMAKE_BUILD_TYPE=Release
    cmake --build "$BUILD/assetx"
fi
rm -rf "$BUILD/data"
"$BUILD/assetx/assetx" --raw "$GAME_APK" "$BUILD/data"
mkdir -p "$BUILD/data/fonts"
cp "$SRC/third_party/silver/Silver.ttf" "$BUILD/data/fonts/"
# always the same bytes for the same data, so that an update need not contain it
find "$BUILD/data" -type f -exec touch -d '2020-01-01 00:00:00 UTC' {} +
(cd "$BUILD/data" && find . -type f | LC_ALL=C sort | TZ=UTC zip -q -X -@ "$STAGE/assets/data.zip")
(cd "$BUILD/data" && find . -type f | LC_ALL=C sort | xargs sha256sum | sha256sum | cut -c1-32) > "$STAGE/assets/data.version"

# --- icon of the game, for the versions that know adaptive icons and for the older ones
unzip -q -o "$GAME_APK" 'res/mipmap-*dpi-v4/ic_launcher*.png' -d "$BUILD/icon"
cp -r "$SRC/android/res/." "$STAGE/res/"
NAME=$( (if [ -n "${APP_NAME:-}" ]; then echo "$APP_NAME"; else cat "$SRC/game-name.txt"; fi) | head -n 1 | tr -d '\r' | sed "s/&/\&amp;/g; s/</\&lt;/g; s/'/\\\\'/g")
printf '<resources>\n    <string name="app_name">%s</string>\n</resources>\n' "$NAME" > "$STAGE/res/values/name.xml"
MANIFEST=$SRC/android/AndroidManifest.xml
if [ -n "${UPDATE_URL:-}" ]; then # for tests: updates from another place, http as well
    sed -i "s|\(name=\"update_url\"[^>]*>\)[^<]*|\1$UPDATE_URL|" "$STAGE/res/values/strings.xml"
    sed 's|<application|<application android:usesCleartextTraffic="true"|' "$MANIFEST" > "$STAGE/AndroidManifest.xml"
    MANIFEST=$STAGE/AndroidManifest.xml
fi
RENAME=
if [ -n "${PACKAGE:-}" ]; then
    sed "s|com.inotia4.offline.update|$PACKAGE.update|" "$MANIFEST" > "$STAGE/TestManifest.xml"
    MANIFEST=$STAGE/TestManifest.xml
    RENAME="--rename-manifest-package $PACKAGE"
fi
if [ -n "${SAVE_ZIP:-}" ]; then
    cp "$SAVE_ZIP" "$STAGE/assets/save.zip"
fi
for D in "$BUILD"/icon/res/mipmap-*dpi-v4; do
    T=$STAGE/res/$(basename "$D" -v4)
    mkdir -p "$T"
    cp "$D/ic_launcher.png" "$D/ic_launcher_foreground.png" "$D/ic_launcher_background.png" "$T/"
done
mkdir -p "$STAGE/res/mipmap-anydpi-v26"
cat > "$STAGE/res/mipmap-anydpi-v26/ic_launcher.xml" <<EOF
<?xml version="1.0" encoding="utf-8"?>
<adaptive-icon xmlns:android="http://schemas.android.com/apk/res/android">
    <background android:drawable="@mipmap/ic_launcher_background" />
    <foreground android:drawable="@mipmap/ic_launcher_foreground" />
</adaptive-icon>
EOF

# --- resources, Java, package
"$TOOLS/aapt2" compile --dir "$STAGE/res" -o "$STAGE/res.zip"
"$TOOLS/aapt2" link -I "$PLATFORM" --manifest "$MANIFEST" $RENAME \
    --min-sdk-version 21 --target-sdk-version 34 \
    --version-code "${VERSION_CODE:-1}" --version-name "${VERSION_NAME:-1.0}" \
    --java "$STAGE/gen" -A "$STAGE/assets" -0 zip -o "$STAGE/app.apk" "$STAGE/res.zip"
javac -nowarn -source 8 -target 8 -classpath "$PLATFORM" -d "$STAGE/classes" \
    $(find "$SDL_JAVA" "$SRC/android/java" "$STAGE/gen" -name '*.java')
"$TOOLS/d8" --release --min-api 21 --lib "$PLATFORM" --output "$STAGE" $(find "$STAGE/classes" -name '*.class')
(cd "$STAGE" && zip -q app.apk classes.dex && zip -q -r app.apk lib)
rm -f "$OUT"
"$TOOLS/zipalign" -f -p 4 "$STAGE/app.apk" "$OUT"
if [ ! -f "$KEYSTORE" ]; then
    keytool -genkeypair -keystore "$KEYSTORE" -storepass android -keypass android -alias offline \
        -keyalg RSA -keysize 2048 -validity 20000 -dname "CN=Inotia 4"
fi
"$TOOLS/apksigner" sign --ks "$KEYSTORE" --ks-pass pass:android "$OUT"
"$TOOLS/apksigner" verify --verbose "$OUT"
ls -l "$OUT"
