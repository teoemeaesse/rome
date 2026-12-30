#!/bin/bash
set -euo pipefail

GREEN='\033[0;32m'
RED='\033[0;31m'
YELLOW='\033[0;33m'
NC='\033[0m'

BUILD_STAMP="standard"
BUILD_STAMP_FILE=".last_build"

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
CORE_PREFIX="${PROJECT_ROOT}/build/core-package"
TOOLS_DIR="${PROJECT_ROOT}/engine/tools"
DIST_DIR="${PROJECT_ROOT}/dist"
SDK_DIR="${PROJECT_ROOT}/sdk"

usage() {
    echo -e "Usage: $0 [options]"
    echo "Options:"
    echo "  --release, -f    Build in release mode with optimizations."
    echo "  --tests, -t      Build and run the core tests."
    echo "  --filter <regex> Run only the tests that match (implies --tests)."
    echo "  --coverage       Report how much of core the tests cover, needs Clang (implies --tests)."
    echo "  --sanitize       Build with address and undefined behaviour sanitizers, without metrics (debug only)."
    echo "  --no-metrics     Build without RM_METRICS."
    echo "  --sdk, -s        Create an SDK in ./sdk instead of a distribution in ./dist."
    echo "  --help, -h       Display this help message."
}

RELEASE_FLAG=""
METRICS_FLAG=""
SANITIZE_FLAG=""
COVERAGE_FLAG=""
TESTS=0
TEST_FILTER=""
SDK=0

cd "$PROJECT_ROOT"

while [ $# -gt 0 ]; do
    case "$1" in
        --release|-f)
            RELEASE_FLAG="--release"
            shift
            ;;
        --tests|-t)
            TESTS=1
            shift
            ;;
        --filter)
            shift
            if [ -z "${1:-}" ]; then
                echo -e "${RED}--filter requires a regex.${NC}"
                exit 1
            fi
            TESTS=1
            TEST_FILTER="$1"
            shift
            ;;
        --coverage)
            TESTS=1
            COVERAGE_FLAG="--coverage"
            shift
            ;;
        --sanitize)
            SANITIZE_FLAG="--sanitize"
            shift
            ;;
        --no-metrics)
            METRICS_FLAG="--no-metrics"
            shift
            ;;
        --sdk|-s)
            SDK=1
            shift
            ;;
        --help|-h)
            usage
            exit 0
            ;;
        *)
            echo -e "${RED}Unknown option: $1${NC}"
            usage
            exit 1
            ;;
    esac
done

if [ -n "$SANITIZE_FLAG" ] && [ -n "$RELEASE_FLAG" ]; then
    echo -e "${RED}--sanitize can't be used with --release.${NC}"
    exit 1
fi

if [ "$TESTS" -eq 1 ]; then
    echo -e "${GREEN}Building core tests...${NC}"
    (cd core && ./build.sh $RELEASE_FLAG $METRICS_FLAG $SANITIZE_FLAG $COVERAGE_FLAG --tests ${TEST_FILTER:+--filter "$TEST_FILTER"})
    echo -e "${YELLOW}Skipping sandbox and packaging because tests are enabled.${NC}"
    echo -e "${GREEN}Root build script completed.${NC}"
    exit 0
fi

if [ -n "$RELEASE_FLAG" ]; then
    BUILD_STAMP="${BUILD_STAMP}-Release"
else
    BUILD_STAMP="${BUILD_STAMP}-Debug"
fi
if [ -n "$SANITIZE_FLAG" ]; then
    BUILD_STAMP="${BUILD_STAMP}-Sanitize"
fi

if [ -f "$BUILD_STAMP_FILE" ]; then
    LAST_BUILD_STAMP=$(cat "$BUILD_STAMP_FILE")
    if [ "$LAST_BUILD_STAMP" != "$BUILD_STAMP" ]; then
        echo -e "${YELLOW}Build type has changed (last: $LAST_BUILD_STAMP, current: $BUILD_STAMP). Cleaning up...${NC}"
        ./clean.sh
    fi
fi

echo "$BUILD_STAMP" > "$BUILD_STAMP_FILE"

package_sdk() {
    echo -e "${GREEN}Creating SDK at ${SDK_DIR}...${NC}"
    rm -rf "$SDK_DIR"
    mkdir -p "$SDK_DIR"

    cp -R "${CORE_PREFIX}/." "$SDK_DIR/"

    shopt -s nullglob
    for plugin_dir in "${PROJECT_ROOT}"/engine/plugins/*/; do
        plugin_name="$(basename "$plugin_dir")"

        if [ -d "${plugin_dir}/include" ]; then
            cp -R "${plugin_dir}/include/." "${SDK_DIR}/include/"
            mkdir -p "${SDK_DIR}/plugins/${plugin_name}"
            cp -R "${plugin_dir}/include" "${SDK_DIR}/plugins/${plugin_name}/"
        fi

        for extension in dylib so; do
            plugin_lib="${plugin_dir}/bin/${plugin_name}.${extension}"
            [ -f "$plugin_lib" ] || continue
            mkdir -p "${SDK_DIR}/lib/plugins/${plugin_name}"
            cp "$plugin_lib" "${plugin_dir}/plugin.json" "${SDK_DIR}/lib/plugins/${plugin_name}/"
        done
    done
    shopt -u nullglob

    mkdir -p "${SDK_DIR}/tools"
    cp "${TOOLS_DIR}"/*.sh "${TOOLS_DIR}"/*.py "${SDK_DIR}/tools/"

    find "$SDK_DIR" -name ".DS_Store" -delete
}

build_plugins() {
    shopt -s nullglob
    for plugin_dir in "${PROJECT_ROOT}"/engine/plugins/*/; do
        "${TOOLS_DIR}/build_plugin.sh" "$plugin_dir" --sdk "$CORE_PREFIX" $RELEASE_FLAG
    done
    shopt -u nullglob
}

echo -e "${GREEN}Building core module...${NC}"
rm -rf "$CORE_PREFIX"
mkdir -p "$CORE_PREFIX"
(cd core && ./build.sh $RELEASE_FLAG $METRICS_FLAG $SANITIZE_FLAG --install --prefix "$CORE_PREFIX")

build_plugins

if [ "$SDK" -eq 1 ]; then
    package_sdk
else
    "${TOOLS_DIR}/build_app.sh" sandbox --sdk "$CORE_PREFIX" $RELEASE_FLAG
    "${TOOLS_DIR}/package_dist.sh" --app sandbox/bin/sandbox --plugins engine/plugins \
        --output "$DIST_DIR" --sdk "$CORE_PREFIX"
fi

echo -e "${GREEN}Root build script completed.${NC}"
