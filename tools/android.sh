#!/bin/zsh
# Local APK build, independent of a global Android Studio configuration.
set -eu
cd "${0:a:h}/.."
root="$PWD"
d="${LEAF_ANDROID_TOOLS:?Set LEAF_ANDROID_TOOLS to the local Android tool folder}"
export PATH="/opt/homebrew/opt/openjdk@21/bin:$PATH"
src="$root/mobile/Android/app/src/main"
out="$root/build/leaf-android"
mkdir -p "$out/generated" "$out/classes" "$out/dex" "$out/keys" "$root/mobile/builds"
python3 tools/pack_apps.py
cd "$out"
sed 's|<manifest |<manifest package="studio.leafdesk.pocket" |' "$src/AndroidManifest.xml" >AndroidManifest.xml
"$d/aapt2" compile --dir "$src/res" -o resources.zip
"$d/aapt2" link -o unsigned.apk -I "$d/android.jar" --manifest AndroidManifest.xml \
  --min-sdk-version 26 --target-sdk-version 35 --version-name 1.1 --version-code 2 --java generated -0 dat -A "$src/assets" resources.zip
javac --release 17 -proc:none -cp "$d/android.jar:$d/zxing.jar" -d classes generated/studio/leafdesk/pocket/R.java "$src"/java/studio/leafdesk/pocket/*.java
jar cf leaf.jar -C classes .
java -cp "$d/r8.jar" com.android.tools.r8.D8 --release --lib "$d/android.jar" --min-api 26 --output dex leaf.jar "$d/zxing.jar"
(cd dex && zip -q -u ../unsigned.apk classes.dex)
javac -cp "$d/apksig.jar" -d . "$root/tools/PackageAndroid.java"
umask 077
if [[ ! -f keys/password ]]; then openssl rand -hex 24 >keys/password; fi
export LEAF_BUILD_PASSWORD="$(cat keys/password)"
if [[ ! -f keys/leaf.p12 ]]; then
  keytool -genkeypair -keystore keys/leaf.p12 -storepass:env LEAF_BUILD_PASSWORD \
      -alias leaf -keyalg RSA -keysize 3072 -validity 8000 -dname 'CN=Leaf Local Build'
fi
apk="$root/mobile/builds/Leaf-Android.apk"
java -cp ".:$d/apksig.jar" PackageAndroid keys/leaf.p12 unsigned.apk "$apk"
chmod 644 "$apk"
"$d/aapt2" dump badging "$apk" | head -15
