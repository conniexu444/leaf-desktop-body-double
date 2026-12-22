#!/bin/zsh
# Package already-compiled local builds. No provisioning or upload.
set -eu
cd "${0:a:h}/.."
ios="${LEAF_IOS_DERIVED:-$PWD/build/ios}"
app="$ios/Build/Products/Release-iphonesimulator/Leaf.app"
[[ -f "$app/PlugIns/LeafWidget.appex/Garden.dat" && -f mobile/builds/Leaf-Android.apk ]]
cmp "$app/Leaf.html" mobile/iOS/Leaf/Leaf.html
cmp "$app/PlugIns/LeafWidget.appex/Garden.dat" mobile/iOS/LeafWidget/Garden.dat
mkdir -p build/day
work=$(mktemp -d "$PWD/build/day/packages.XXXXXX")
ditto -c -k --norsrc --keepParent "$app" "$work/Leaf-iOS-Simulator.zip"
cd mobile
zip -qrX "$work/Leaf-iPhone-Project.zip" iOS -x '*xcuserdata*' '*/DerivedData/*' '*.DS_Store' '*/build/*'
zip -qrX "$work/Leaf-Android-Project.zip" Android -x '*/build/*' '*/.gradle/*' '*/.idea/*' '*/local.properties' '*.DS_Store'
mv "$work"/*.zip builds/
cd ..
python3 tests/artifacts.py
