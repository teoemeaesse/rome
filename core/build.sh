#!/bin/bash
set -euo pipefail

GREEN='\033[0;32m'
RED='\033[0;31m'
NC='\033[0m'

usage() {
    echo -e "Usage: $0 [options]"
    echo "Options:"
    echo "  --release, -f           Build in Release mode (default: Debug)"
    echo "  --tests, -t             Configure & build tests (BUILD_TESTS=ON), then run them"
    echo "  --no-metrics            Build without RM_METRICS"
    echo "  --fresh                 Delete build/ before configuring"
    echo "  --install, -i           Install core package after build"
    echo "  --prefix <path>         Install prefix (default: ../dist)"
    echo "  --help, -h              Show this help"
}

BUILD_TYPE="Debug"
BUILD_TESTS="OFF"
ENABLE_METRICS="ON"
FRESH=0
DO_INSTALL=0
INSTALL_PREFIX="../dist"

while [ $# -gt 0 ]; do
    case "$1" in
        --release|-f) BUILD_TYPE="Release"; shift ;;
        --tests|-t)   BUILD_TESTS="ON"; shift ;;
        --no-metrics) ENABLE_METRICS="OFF"; shift ;;
        --fresh)      FRESH=1; shift ;;
        --install|-i) DO_INSTALL=1; shift ;;
        --prefix)
            shift
            if [ -z "${1:-}" ]; then
                echo -e "${RED}--prefix requires a path.${NC}"
                exit 1
            fi
            INSTALL_PREFIX="$1"
            shift
            ;;
        --help|-h) usage; exit 0 ;;
        *)
            echo -e "${RED}Unknown option: $1${NC}"
            usage
            exit 1
            ;;
    esac
done

if command -v ninja >/dev/null 2>&1; then
    export CMAKE_GENERATOR=Ninja
fi

if [ $FRESH -eq 1 ]; then
    echo -e "${GREEN}Removing build/ (fresh configure)...${NC}"
    rm -rf build
fi

echo -e "${GREEN}Configuring (type=${BUILD_TYPE}, tests=${BUILD_TESTS}, metrics=${ENABLE_METRICS})...${NC}"
cmake -S . -B build \
    -DCMAKE_BUILD_TYPE="${BUILD_TYPE}" \
    -DBUILD_TESTS="${BUILD_TESTS}" \
    -DENABLE_METRICS="${ENABLE_METRICS}" \
    -DCMAKE_INSTALL_MESSAGE=NEVER \
    -DCMAKE_INSTALL_LIBDIR=lib \
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON

echo -e "${GREEN}Building...${NC}"
cmake --build build --parallel "$(getconf _NPROCESSORS_ONLN)"

if [ "${BUILD_TESTS}" = "ON" ]; then
    echo -e "${GREEN}Running tests...${NC}"
    ctest --test-dir build --output-on-failure
fi

if [ $DO_INSTALL -eq 1 ]; then
    echo -e "${GREEN}Installing core to ${INSTALL_PREFIX}...${NC}"
    cmake --install build --prefix "${INSTALL_PREFIX}"
fi

echo -e "${GREEN}Done.${NC}"
