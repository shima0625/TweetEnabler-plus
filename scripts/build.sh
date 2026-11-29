#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
: "${THEOS:?Set THEOS to your Theos installation}"
TC="${TC:-$THEOS/toolchain/linux/iphone/bin}"
SDK="${SDK:-$THEOS/sdks/iPhoneOS9.3.sdk}"
for arch in armv7 arm64; do
 "$TC/clang" -target "$arch-apple-ios9.0" -isysroot "$SDK" -fobjc-arc -fblocks -dynamiclib src/TETransportNative.m -I "$THEOS/vendor/include" -F "$THEOS/vendor/lib" -framework Foundation -framework CFNetwork -framework UIKit -framework WebKit -framework QuartzCore -framework CoreGraphics -framework CoreText -L "$THEOS/vendor/lib" -lsubstrate -install_name '/Library/Application Support/TweetEnabler/TETransportFix.dylib' -o "TETransportFix.$arch.dylib" -B "$TC"
done
"$TC/lipo" -create TETransportFix.armv7.dylib TETransportFix.arm64.dylib -output TETransportFix.dylib
"$TC/ldid" -S TETransportFix.dylib
