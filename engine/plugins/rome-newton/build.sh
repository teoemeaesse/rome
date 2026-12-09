#!/usr/bin/env bash
set -euo pipefail

GREEN='\033[0;32m'
RED='\033[0;31m'
YELLOW='\033[0;33m'
NC='\033[0m'

usage() {
    echo "Usage: $0 --core <path-to-core> [--debug|--release|-f]"
    echo
    echo "Examples:"
    echo "  $0 --core ../../../core"
    echo "  $0 -c ../../../core --release"
}

fail() {
    echo -e "${RED}$1${NC}" >&2
    exit 1
}

require_command() {
    local command_name="$1"

    if ! command -v "$command_name" >/dev/null 2>&1; then
        fail "Required command not found: ${command_name}"
    fi
}

resolve_dir() {
    local path="$1"

    if [ ! -d "$path" ]; then
        return 1
    fi

    cd "$path" && pwd
}

generate_digest() {
    local digest_build_dir

    mkdir -p "$BUILD_DIR"
    digest_build_dir="$(mktemp -d "${BUILD_DIR}/plugin_digest.XXXXXX")"

    (
        trap 'rm -rf "$digest_build_dir"' EXIT

        cat > "${digest_build_dir}/CMakeLists.txt" <<DIGEST_CMAKE
cmake_minimum_required(VERSION 3.14)
project(generate_digest LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(core CONFIG REQUIRED PATHS "${CORE_PREFIX}" NO_DEFAULT_PATH)

add_executable(generate_digest "${TOOLS_DIR}/generate_digest.cpp")
target_link_libraries(generate_digest PRIVATE core::core)
set_target_properties(
  generate_digest
  PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${digest_build_dir}/bin"
             BUILD_RPATH "${CORE_PREFIX}/lib")
DIGEST_CMAKE

        cmake -S "$digest_build_dir" -B "${digest_build_dir}/build" -DCMAKE_BUILD_TYPE=Release >/dev/null
        cmake --build "${digest_build_dir}/build" >/dev/null

        "${digest_build_dir}/bin/generate_digest" "$SCRIPT_DIR"
    )
}

update_digest() {
    local digest

    digest="$(generate_digest)"
    python3 "${TOOLS_DIR}/write_digest.py" "${SCRIPT_DIR}/plugin.json" "$digest"
}

require_command python3
require_command cmake
require_command mktemp

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_TYPE="Debug"
CORE_DIR=""

while [ "$#" -gt 0 ]; do
    case "$1" in
        -c|--core)
            option="$1"
            shift
            [ "$#" -gt 0 ] || fail "${option} requires a path."
            CORE_DIR="$1"
            ;;
        --debug)
            BUILD_TYPE="Debug"
            ;;
        --release|-f)
            BUILD_TYPE="Release"
            ;;
        -h|--help)
            usage
            exit 0
            ;;
        *)
            fail "Unknown option: $1"
            ;;
    esac
    shift
done

[ -n "$CORE_DIR" ] || {
    usage
    exit 1
}

CORE_DIR="$(resolve_dir "$CORE_DIR")" || fail "Core directory does not exist: ${CORE_DIR}"

if [ ! -f "${CORE_DIR}/CMakeLists.txt" ] || [ ! -d "${CORE_DIR}/include/rm" ]; then
    fail "Expected --core/-c to point at the core source directory."
fi

REPO_ROOT="$(cd "${CORE_DIR}/.." && pwd)"
CORE_PREFIX="${REPO_ROOT}/build/core-package"
CORE_CONFIG="${CORE_PREFIX}/lib/cmake/core/coreConfig.cmake"
TOOLS_DIR="${REPO_ROOT}/engine/tools"

if [ ! -f "$CORE_CONFIG" ]; then
    fail "Core package not found at ${CORE_CONFIG}. Run ./build.sh from the repository root first."
fi

if [ ! -f "${TOOLS_DIR}/generate_digest.cpp" ] || [ ! -f "${TOOLS_DIR}/write_digest.py" ]; then
    fail "Digest tools not found in ${TOOLS_DIR}."
fi

BUILD_DIR="${SCRIPT_DIR}/build"
OUTPUT_DIR="${SCRIPT_DIR}/bin"

rm -rf "$BUILD_DIR"
mkdir -p "$BUILD_DIR" "$OUTPUT_DIR"

update_digest

if command -v ninja >/dev/null 2>&1; then
    export CMAKE_GENERATOR=Ninja
fi

cmake -S "$SCRIPT_DIR" -B "$BUILD_DIR" \
    -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
    -DCORE_PREFIX="$CORE_PREFIX"
cmake --build "$BUILD_DIR" --parallel "$(getconf _NPROCESSORS_ONLN)"

echo -e "${GREEN}Built plugin:${NC} ${OUTPUT_DIR}"
