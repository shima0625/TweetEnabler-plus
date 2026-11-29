#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
: "${THEOS:?Set THEOS to your Theos installation}"
TC="${TC:-$THEOS/toolchain/linux/iphone/bin}"
SDK="${SDK:-$THEOS/sdks/iPhoneOS9.3.sdk}"
mkdir -p build
"$TC/clang" -target arm64-apple-ios9.0 -isysroot "$SDK" -fobjc-arc -fblocks tests/session-input-tests.m -I src -framework Foundation -framework CFNetwork -framework Security -o build/session-input-tests -B "$TC"
"$TC/ldid" -S build/session-input-tests
