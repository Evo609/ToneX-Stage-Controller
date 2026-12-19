#!/bin/sh
# Builds ToneX-Stage.apk with the plain tools of the Android SDK (no Gradle): aapt2, javac, d8, zipalign, apksigner.
# The SDK comes from fetch_sdk.py. The signing key is made once and kept in keystore/ (keep it: updates need it).
set -e
cd "$(dirname "$0")"
SDK=${ANDROID_SDK:-$HOME/android-sdk}
BT=$SDK/build-tools/37.0.0
JAR=$SDK/platforms/android-37.0/android.jar
APP=app/src/main
OUT=build
VERSION=$(sed -n 's/.*android:versionName="\([^"]*\)".*/\1/p' $APP/AndroidManifest.xml)
rm -rf $OUT && mkdir -p $OUT/gen $OUT/classes $OUT/dex
"$BT/aapt2" compile --dir $APP/res -o $OUT/res.zip
# the package is set here, as Gradle sets it from its namespace
sed 's/<manifest /<manifest package="io.github.tonexstage" /' $APP/AndroidManifest.xml > $OUT/AndroidManifest.xml
"$BT/aapt2" link -I "$JAR" --manifest $OUT/AndroidManifest.xml -A $APP/assets -o $OUT/base.apk $OUT/res.zip \
    --java $OUT/gen --auto-add-overlay -0 webp
javac --release 11 -parameters -encoding UTF-8 -Xlint:-options -classpath "$JAR" -d $OUT/classes \
    $(find $APP/java $OUT/gen -name '*.java')
"$BT/d8" --release --min-api 29 --lib "$JAR" --output $OUT/dex $(find $OUT/classes -name '*.class')
(cd $OUT/dex && zip -q ../base.apk classes.dex)
"$BT/zipalign" -f -p 4 $OUT/base.apk $OUT/aligned.apk
mkdir -p keystore
[ -f keystore/release.jks ] || keytool -genkeypair -keystore keystore/release.jks -storepass tonexstage -keypass tonexstage \
    -alias tonexstage -keyalg RSA -keysize 3072 -validity 10000 -dname "CN=ToneX Stage, O=ToneX Stage contributors"
"$BT/apksigner" sign --ks keystore/release.jks --ks-pass pass:tonexstage --ks-key-alias tonexstage \
    --out "ToneX-Stage-$VERSION.apk" $OUT/aligned.apk
"$BT/apksigner" verify "ToneX-Stage-$VERSION.apk"
echo "ToneX-Stage-$VERSION.apk"
