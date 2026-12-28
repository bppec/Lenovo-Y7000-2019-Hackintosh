#!/bin/bash
set -eu
cd "$(dirname "$0")"
p='双屏亮度.app/Contents'
mkdir -p "$p/MacOS" "$p/Resources"
iconutil -c icns PanelLight.iconset -o "$p/Resources/PanelLight.icns"
plutil -lint Info.plist
cp Info.plist "$p/Info.plist"
clang -arch x86_64 -mmacosx-version-min=13.0 -fobjc-arc -O2 -Wall -Wextra -Werror -Wno-deprecated-declarations main.m -framework ServiceManagement -framework Cocoa -framework IOKit -framework Carbon -framework CoreGraphics -o "$p/MacOS/PanelLight"
codesign -s - --force "双屏亮度.app"
codesign --verify --strict "双屏亮度.app"
