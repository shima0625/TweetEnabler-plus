#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
: "${THEOS:?Set THEOS to your Theos installation}"
TC="${TC:-$THEOS/toolchain/linux/iphone/bin}"
SDK="${SDK:-$THEOS/sdks/iPhoneOS9.3.sdk}"
OUTPUT_DIR="${OUTPUT_DIR:-build/standalone}"
BUILD_VERSION="$(cat VERSION)"
[[ "$BUILD_VERSION" =~ ^[A-Za-z0-9][A-Za-z0-9.+:~_-]*$ ]] || { echo "Invalid VERSION" >&2; exit 1; }
mkdir -p "$OUTPUT_DIR"
python3 scripts/build-stamp.py begin "$OUTPUT_DIR"
for arch in armv7 arm64; do
 "$TC/clang" -target "$arch-apple-ios9.0" -isysroot "$SDK" -fobjc-arc -fblocks -DTE_INDEPENDENT_BUILD=1 "-DTE_BUILD_VERSION=\"$BUILD_VERSION\"" -dynamiclib src/TETransportNative.m -I "$THEOS/vendor/include" -F "$THEOS/vendor/lib" -framework Foundation -framework Security -framework CFNetwork -framework UIKit -framework WebKit -framework QuartzCore -framework CoreGraphics -framework CoreText -L "$THEOS/vendor/lib" -lsubstrate -install_name '/Library/MobileSubstrate/DynamicLibraries/TweetEnablerPlus.dylib' -o "$OUTPUT_DIR/TETransportFix.$arch.dylib" -B "$TC"
done
"$TC/lipo" -create "$OUTPUT_DIR/TETransportFix.armv7.dylib" "$OUTPUT_DIR/TETransportFix.arm64.dylib" -output "$OUTPUT_DIR/TETransportFix.dylib"
"$TC/ldid" -S "$OUTPUT_DIR/TETransportFix.dylib"
python3 scripts/build-stamp.py finish "$OUTPUT_DIR"
