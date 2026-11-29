#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
: "${THEOS:?Set THEOS to your Theos installation}"
TC="${TC:-$THEOS/toolchain/linux/iphone/bin}"
SDK="${SDK:-$THEOS/sdks/iPhoneOS9.3.sdk}"
mkdir -p build
"$TC/clang" -target arm64-apple-ios9.0 -isysroot "$SDK" -fobjc-arc -fblocks tests/protocol-tests.m -I src -I "$THEOS/vendor/include" -F "$THEOS/vendor/lib" -framework Foundation -framework Security -framework CFNetwork -framework UIKit -framework WebKit -L "$THEOS/vendor/lib" -lsubstrate -o build/standalone-protocol-tests -B "$TC"
"$TC/ldid" -S build/standalone-protocol-tests
