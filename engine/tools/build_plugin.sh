#!/bin/bash
set -euo pipefail

source "$(dirname "${BASH_SOURCE[0]}")/common.sh"

usage() {
    echo "Usage: $0 <plugin-dir> [options]"
    echo "Options:"
    echo "  --release, -f    Build in Release mode (default: Debug)"
    echo "  --sdk <path>     SDK or core package to build against (default: this SDK)"
    echo "  --help, -h       Show this help"
}

PLUGIN_DIR=""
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
            [ -z "$PLUGIN_DIR" ] || fail "Only one plugin directory can be built at a time."
            PLUGIN_DIR="$1"
            shift
            ;;
    esac
done

[ -n "$PLUGIN_DIR" ] || { usage; exit 1; }
[ -d "$PLUGIN_DIR" ] || fail "Plugin directory does not exist: ${PLUGIN_DIR}. Create it with create_plugin.sh."
PLUGIN_DIR="$(resolve_dir "$PLUGIN_DIR")"
SDK="$(resolve_sdk "$SDK")"

[ -f "${PLUGIN_DIR}/plugin.json" ] || fail "No plugin.json in ${PLUGIN_DIR}"
[ -f "${PLUGIN_DIR}/CMakeLists.txt" ] || fail "No CMakeLists.txt in ${PLUGIN_DIR}"

require_command cmake
require_command python3

digest="$("${SDK}/bin/generate_digest" "$PLUGIN_DIR")"
python3 "${TOOLS_DIR}/write_digest.py" "${PLUGIN_DIR}/plugin.json" "$digest"

use_ninja
echo -e "${GREEN}Building plugin $(basename "$PLUGIN_DIR") (type=${BUILD_TYPE})...${NC}"
cmake -S "$PLUGIN_DIR" -B "${PLUGIN_DIR}/build" \
    -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
    -DCORE_PREFIX="$SDK" \
    -DCMAKE_BUILD_WITH_INSTALL_RPATH=ON \
    "-DCMAKE_INSTALL_RPATH=${RPATH_ORIGIN}/../.."
cmake --build "${PLUGIN_DIR}/build" --parallel "$(cpu_count)"
