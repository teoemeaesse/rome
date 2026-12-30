#!/bin/bash
set -euo pipefail

source "$(dirname "${BASH_SOURCE[0]}")/common.sh"

usage() {
    echo "Usage: $0 --app <executable> --plugins <dir> --output <dir> [--sdk <path>]"
    echo "Options:"
    echo "  --app <path>       App executable built with build_app.sh"
    echo "  --plugins <path>   Directory with one folder per plugin, built with build_plugin.sh"
    echo "  --output <path>    Distribution directory to create (replaced if it exists)"
    echo "  --sdk <path>       SDK or core package the app was built against (default: this SDK)"
    echo "  --help, -h         Show this help"
}

APP=""
PLUGINS_DIR=""
OUTPUT_DIR=""
SDK=""

while [ $# -gt 0 ]; do
    case "$1" in
        --app|--plugins|--output|--sdk)
            [ $# -ge 2 ] || fail "$1 requires a path."
            case "$1" in
                --app) APP="$2" ;;
                --plugins) PLUGINS_DIR="$2" ;;
                --output) OUTPUT_DIR="$2" ;;
                --sdk) SDK="$2" ;;
            esac
            shift 2
            ;;
        --help|-h) usage; exit 0 ;;
        *) usage; fail "Unknown option: $1" ;;
    esac
done

[ -n "$APP" ] && [ -n "$PLUGINS_DIR" ] && [ -n "$OUTPUT_DIR" ] || { usage; exit 1; }
[ -f "$APP" ] || fail "App executable not found: ${APP}"
[ -d "$PLUGINS_DIR" ] || fail "Plugins directory does not exist: ${PLUGINS_DIR}"
PLUGINS_DIR="$(resolve_dir "$PLUGINS_DIR")"
SDK="$(resolve_sdk "$SDK")"

echo -e "${GREEN}Creating distribution at ${OUTPUT_DIR}...${NC}"
rm -rf "$OUTPUT_DIR"
mkdir -p "${OUTPUT_DIR}/bin"

cp "$APP" "${SDK}/lib/libcore.${LIBRARY_EXTENSION}" "$OUTPUT_DIR/"

shopt -s nullglob
for plugin_dir in "$PLUGINS_DIR"/*/; do
    plugin_name="$(basename "$plugin_dir")"
    [ -f "${plugin_dir}plugin.json" ] || continue

    plugin_lib="${plugin_dir}${plugin_name}.${LIBRARY_EXTENSION}"
    [ -f "$plugin_lib" ] || plugin_lib="${plugin_dir}bin/${plugin_name}.${LIBRARY_EXTENSION}"
    [ -f "$plugin_lib" ] || fail "Plugin ${plugin_name} is not built: no ${plugin_name}.${LIBRARY_EXTENSION}"

    mkdir -p "${OUTPUT_DIR}/bin/${plugin_name}"
    cp "$plugin_lib" "${plugin_dir}plugin.json" "${OUTPUT_DIR}/bin/${plugin_name}/"
done
shopt -u nullglob
