#!/bin/bash
set -eu
cd "$(dirname "$0")"
sdk=$(xcrun --show-sdk-path)
flags=(-arch x86_64 -mmacosx-version-min=26.0 -isysroot "$sdk" -nostdinc -isystem "$sdk/System/Library/Frameworks/Kernel.framework/Headers" -isystem "$(clang -print-resource-dir)/include" -DKERNEL -mkernel -Wno-deprecated-declarations -O2 -Wall)
mkdir -p build Y7000NumLock.kext/Contents/MacOS
clang "${flags[@]}" -c module.c -o build/module.o
clang++ "${flags[@]}" -fapple-kext -std=c++17 -fno-rtti -fno-exceptions -c Y7000NumLock.cpp -o build/driver.o
clang -arch x86_64 -isysroot "$sdk" -nostdlib -Wl,-kext -Wl,-undefined,dynamic_lookup build/module.o build/driver.o -lkmod -lkmodc++ -o Y7000NumLock.kext/Contents/MacOS/Y7000NumLock
plutil -lint Y7000NumLock.kext/Contents/Info.plist
