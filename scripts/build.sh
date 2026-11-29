#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
: "${THEOS:?Set THEOS to your Theos installation}"
exec make "$@"
