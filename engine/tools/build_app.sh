#!/bin/bash
set -euo pipefail

source "$(dirname "${BASH_SOURCE[0]}")/common.sh"

usage() {
    echo "Usage: $0 <app-dir> [options]"
    echo "Options:"
    echo "  --release, -f    Build in Release mode (default: Debug)"
    echo "  --sdk <path>     SDK or core package to build against (default: this SDK)"
    echo "  --help, -h       Show this help"
}

APP_DIR=""
BUILD_TYPE="Debug"
SDK=""

while [ $# -gt 0 ]; do
    case "$1" in
        --release|-f) BUILD_TYPE="Release"; shift ;;
        --sdk)
            [ $# -ge 2 ] || fail "--sdk requires a path."
            SDK="$2"
            shift 2
            ;;
        --help|-h) usage; exit 0 ;;
        -*) usage; fail "Unknown option: $1" ;;
        *)
            [ -z "$APP_DIR" ] || fail "Only one app directory can be built at a time."
            APP_DIR="$1"
            shift
            ;;
    esac
done

[ -n "$APP_DIR" ] || { usage; exit 1; }
[ -d "$APP_DIR" ] || fail "App directory does not exist: ${APP_DIR}"
APP_DIR="$(resolve_dir "$APP_DIR")"
SDK="$(resolve_sdk "$SDK")"

require_command cmake

use_ninja
echo -e "${GREEN}Building app $(basename "$APP_DIR") (type=${BUILD_TYPE})...${NC}"
cmake -S "$APP_DIR" -B "${APP_DIR}/build" \
    -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
    -DCORE_PREFIX="$SDK" \
    -DCMAKE_PREFIX_PATH="$SDK" \
    -DCMAKE_BUILD_WITH_INSTALL_RPATH=ON \
    "-DCMAKE_INSTALL_RPATH=${RPATH_ORIGIN}"
cmake --build "${APP_DIR}/build" --parallel "$(cpu_count)"
