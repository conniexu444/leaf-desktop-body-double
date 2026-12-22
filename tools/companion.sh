#!/bin/zsh
set -eu
cd "${0:a:h}/.."
: "${LEAF_PORT:?Run zsh leaf.sh desk with the board port}"
base="build/leaf/bundle/Contents"
mkdir -p "$base"/{MacOS,Resources/web} build/leaf/Leaf.iconset
swiftc -swift-version 5 -module-cache-path build/swift-cache -O companion/*.swift -o build/leaf/LeafDesk
cp build/leaf/LeafDesk "$base/MacOS/"
cp companion/Info.plist "$base/"
/usr/libexec/PlistBuddy -c "Add :LeafUSBPort string $LEAF_PORT" "$base/Info.plist"
cp web/* "$base/Resources/web/"
mkdir -p "$base/Resources/Fonts"
cp companion/Fonts/{Gaegu-Bold.ttf,OFL.txt} "$base/Resources/Fonts/"
for size in 16 32 128 256 512; do
    sips -z $size $size web/icon.png --out build/leaf/Leaf.iconset/icon_${size}x${size}.png >/dev/null
    double=$(( size*2 ))
    sips -z $double $double web/icon.png --out build/leaf/Leaf.iconset/icon_${size}x${size}@2x.png >/dev/null
done
python3 tools/icon.py "$base/Resources/Leaf.icns"
codesign --force --sign - --timestamp=none build/leaf/bundle
codesign --verify --strict build/leaf/bundle
if [[ "${1:-}" = "stage" ]]; then exit 0; fi
mkdir -p "Leaf Desk.app/Contents"
cp -R -X "$base/" "Leaf Desk.app/Contents/"
codesign --verify "Leaf Desk.app"
