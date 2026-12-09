#!/usr/bin/env bash
set -euo pipefail

GREEN='\033[0;32m'
RED='\033[0;31m'
NC='\033[0m'

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

usage() {
    echo -e "Usage: $0 [options]"
    echo "Options:"
    echo "  --release, -f           Build in Release mode (default: Debug)"
    echo "  --core-prefix <path>    Core install prefix (default: ../build/core-package)"
    echo "  --help, -h              Show this help"
}

BUILD_TYPE="Debug"
CORE_PREFIX="${SCRIPT_DIR}/../build/core-package"

while [ $# -gt 0 ]; do
    case "$1" in
        --release|-f) BUILD_TYPE="Release"; shift ;;
        --core-prefix)
            shift
            if [ -z "${1:-}" ]; then
                echo -e "${RED}--core-prefix requires a path.${NC}"
                exit 1
            fi
            CORE_PREFIX="$1"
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

if [ ! -d "$CORE_PREFIX" ]; then
    echo -e "${RED}Core prefix not found: ${CORE_PREFIX}. Run ./build.sh from the repository root first.${NC}"
    exit 1
fi
CORE_PREFIX="$(cd "$CORE_PREFIX" && pwd)"

if command -v ninja >/dev/null 2>&1; then
    export CMAKE_GENERATOR=Ninja
fi

echo -e "${GREEN}Configuring sandbox (type=${BUILD_TYPE})...${NC}"
cmake -S "$SCRIPT_DIR" -B "${SCRIPT_DIR}/build" \
    -DCMAKE_BUILD_TYPE="${BUILD_TYPE}" \
    -DCORE_PREFIX="${CORE_PREFIX}"

echo -e "${GREEN}Building sandbox...${NC}"
cmake --build "${SCRIPT_DIR}/build" --parallel "$(getconf _NPROCESSORS_ONLN)"

echo -e "${GREEN}Done.${NC}"
