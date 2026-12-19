#!/bin/sh
# Builds ToneX-Stage-<version>.aab for Google Play (Play needs an Android App Bundle, not an APK).
# Needs bundletool-all-*.jar: download it from https://github.com/google/bundletool/releases and run
#     BUNDLETOOL=/path/to/bundletool-all-1.18.3.jar ./build-aab.sh
# It runs build.sh first (classes, dex, key), then repackages the same code and resources as a bundle module.
# The bundle is signed with the same key as the APK (keystore/release.jks): that is the UPLOAD key for Play App Signing.
set -e
cd "$(dirname "$0")"
: "${BUNDLETOOL:?set BUNDLETOOL to the path of bundletool-all-*.jar}"
./build.sh
SDK=${ANDROID_SDK:-$HOME/android-sdk}
BT=$SDK/build-tools/37.0.0
JAR=$SDK/platforms/android-37.0/android.jar
APP=app/src/main
OUT=build
VERSION=$(sed -n 's/.*android:versionName="\([^"]*\)".*/\1/p' $APP/AndroidManifest.xml)
# resources and manifest in the protobuf format that bundles use
"$BT/aapt2" link --proto-format -I "$JAR" --manifest $OUT/AndroidManifest.xml -A $APP/assets -o $OUT/proto.apk \
    $OUT/res.zip --auto-add-overlay -0 webp
rm -rf $OUT/module && mkdir -p $OUT/module/manifest $OUT/module/dex
(cd $OUT/module && unzip -q ../proto.apk && mv AndroidManifest.xml manifest/AndroidManifest.xml)
cp $OUT/dex/classes.dex $OUT/module/dex/classes.dex
(cd $OUT/module && zip -q -r ../base.zip .)
rm -f "$OUT/ToneX-Stage-$VERSION.aab"
java -jar "$BUNDLETOOL" build-bundle --modules=$OUT/base.zip --output="$OUT/ToneX-Stage-$VERSION.aab"
jarsigner -keystore keystore/release.jks -storepass tonexstage -keypass tonexstage \
    -sigalg SHA256withRSA -digestalg SHA-256 "$OUT/ToneX-Stage-$VERSION.aab" tonexstage
cp "$OUT/ToneX-Stage-$VERSION.aab" .
echo "ToneX-Stage-$VERSION.aab"
