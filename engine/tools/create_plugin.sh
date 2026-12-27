#!/bin/bash
set -euo pipefail

source "$(dirname "${BASH_SOURCE[0]}")/common.sh"

usage() {
    echo "Usage: $0 <PluginName> [output-dir] [--sdk <path>]"
    echo
    echo "Creates <output-dir>/<PluginName> (default output-dir: current directory)."
    echo "  --sdk <path>    SDK or core package providing the helpers (default: this SDK)"
}

confirm_create() {
    local answer

    echo -e "${YELLOW}Create plugin template?${NC}"
    echo "  Plugin: ${PLUGIN_NAME}"
    echo "  Directory will be created: ${PLUGIN_ROOT}"
    echo "  Version: ${VERSION_MAJOR}.${VERSION_MINOR}.${VERSION_PATCH}"
    echo "  Author: ${AUTHOR}"
    echo "  Date: ${DATE}"
    echo
    read -r -p "Proceed? y/n " answer || fail "Aborted."

    case "$answer" in
        y|Y|yes|Yes|YES) ;;
        *) fail "Aborted." ;;
    esac
}

PLUGIN_NAME=""
OUTPUT_DIR="."
OUTPUT_SET=0
SDK=""

while [ $# -gt 0 ]; do
    case "$1" in
        --sdk)
            [ $# -ge 2 ] || fail "--sdk requires a path."
            SDK="$2"
            shift 2
            ;;
        -h|--help) usage; exit 0 ;;
        -*) usage; fail "Unknown option: $1" ;;
        *)
            if [ -z "$PLUGIN_NAME" ]; then
                PLUGIN_NAME="$1"
            elif [ "$OUTPUT_SET" -eq 0 ]; then
                OUTPUT_DIR="$1"
                OUTPUT_SET=1
            else
                usage
                exit 1
            fi
            shift
            ;;
    esac
done

[ -n "$PLUGIN_NAME" ] || { usage; exit 1; }

if ! [[ "$PLUGIN_NAME" =~ ^[A-Za-z_][A-Za-z0-9_]*$ ]]; then
    fail "Plugin name must match ^[A-Za-z_][A-Za-z0-9_]*$."
fi

require_command python3
require_command date
require_command id

SDK="$(resolve_sdk "$SDK")"
mkdir -p "$OUTPUT_DIR"
PLUGIN_ROOT="$(resolve_dir "$OUTPUT_DIR")/${PLUGIN_NAME}"

if [ -e "$PLUGIN_ROOT" ]; then
    fail "Plugin root already exists: ${PLUGIN_ROOT}"
fi

AUTHOR="$(id -un 2>/dev/null || printf 'unknown')"
DATE="$(date +%F)"
VERSION_MAJOR=0
VERSION_MINOR=1
VERSION_PATCH=0
DESCRIPTION="${PLUGIN_NAME} plugin"

confirm_create

UUID="$("${SDK}/bin/generate_uuid")"

mkdir -p "${PLUGIN_ROOT}/src" "${PLUGIN_ROOT}/include"

cat > "${PLUGIN_ROOT}/CMakeLists.txt" <<'EOF'
cmake_minimum_required(VERSION 3.14)

get_filename_component(PLUGIN_NAME "${CMAKE_CURRENT_SOURCE_DIR}" NAME)
project(${PLUGIN_NAME} LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CORE_PREFIX
    ""
    CACHE PATH "Path to the SDK or core package")
if(NOT CORE_PREFIX)
  message(FATAL_ERROR "CORE_PREFIX is not set. Configure with -DCORE_PREFIX=/path/to/sdk")
endif()

find_package(core CONFIG REQUIRED PATHS "${CORE_PREFIX}" NO_DEFAULT_PATH)

file(GLOB_RECURSE PLUGIN_SOURCES CONFIGURE_DEPENDS
     "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
     "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cxx"
     "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cc")
file(GLOB_RECURSE PLUGIN_HEADERS CONFIGURE_DEPENDS
     "${CMAKE_CURRENT_SOURCE_DIR}/include/*.hpp"
     "${CMAKE_CURRENT_SOURCE_DIR}/include/*.h")

list(FIND PLUGIN_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/plugin.cpp" PLUGIN_ENTRYPOINT_INDEX)
if(PLUGIN_ENTRYPOINT_INDEX EQUAL -1)
  message(FATAL_ERROR "Plugins must define src/plugin.cpp")
endif()

add_library(${PROJECT_NAME} SHARED ${PLUGIN_SOURCES} ${PLUGIN_HEADERS})

target_compile_definitions(${PROJECT_NAME} PRIVATE RM_ASSERTS_ON)
target_include_directories(${PROJECT_NAME} PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(${PROJECT_NAME} PUBLIC core::core)

if(CMAKE_BUILD_TYPE STREQUAL "Release")
  target_compile_definitions(${PROJECT_NAME} PRIVATE NDEBUG)
  target_compile_options(${PROJECT_NAME} PRIVATE -O3)
elseif(CMAKE_BUILD_TYPE STREQUAL "Debug")
  target_compile_definitions(${PROJECT_NAME} PRIVATE RM_DEBUG_ON)
  target_compile_options(${PROJECT_NAME} PRIVATE -g)
endif()

set_target_properties(
  ${PROJECT_NAME}
  PROPERTIES PREFIX ""
             LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/bin")
EOF

cat > "${PLUGIN_ROOT}/README.md" <<EOF
# ${PLUGIN_NAME}

Engine plugin.

## Layout

- \`plugin.json\` - plugin metadata
- \`CMakeLists.txt\` - standardized plugin build file
- \`src/plugin.cpp\` - required plugin entrypoints
- \`src/\` - plugin source files
- \`include/\` - plugin header files

## Build

With the SDK's tools:

\`\`\`sh
tools/build_plugin.sh path/to/${PLUGIN_NAME}              # Debug
tools/build_plugin.sh path/to/${PLUGIN_NAME} --release    # Release
\`\`\`

The plugin binary is written to \`bin/\`. Delete \`build/\` and \`bin/\` to clean.
EOF

cat > "${PLUGIN_ROOT}/src/plugin.cpp" <<'EOF'
#include "rm/ecs/ecs.hpp"
#include "rm/plugin/plugin.hpp"

using namespace rome;
using namespace rome::core;

extern "C" RM_PLUGIN_API b8 rome_load_plugin(ECS& ecs) {
    (void)ecs;
    return true;
}

extern "C" RM_PLUGIN_API void rome_unload_plugin(ECS& ecs) {
    (void)ecs;
}
EOF

DIGEST="$("${SDK}/bin/generate_digest" "$PLUGIN_ROOT")"

PLUGIN_NAME="$PLUGIN_NAME" \
UUID="$UUID" \
AUTHOR="$AUTHOR" \
DATE="$DATE" \
DIGEST="$DIGEST" \
DESCRIPTION="$DESCRIPTION" \
VERSION_MAJOR="$VERSION_MAJOR" \
VERSION_MINOR="$VERSION_MINOR" \
VERSION_PATCH="$VERSION_PATCH" \
python3 - <<'PY' > "${PLUGIN_ROOT}/plugin.json"
import json
import os

data = {
    "name": os.environ["PLUGIN_NAME"],
    "uuid": os.environ["UUID"],
    "version": {
        "major": int(os.environ["VERSION_MAJOR"]),
        "minor": int(os.environ["VERSION_MINOR"]),
        "patch": int(os.environ["VERSION_PATCH"]),
    },
    "author": os.environ["AUTHOR"],
    "date": os.environ["DATE"],
    "description": os.environ["DESCRIPTION"],
    "digest": os.environ["DIGEST"],
}

print(json.dumps(data, indent=2))
PY

echo -e "${GREEN}Created plugin template:${NC} ${PLUGIN_ROOT}"
echo -e "${YELLOW}Next:${NC} ${TOOLS_DIR}/build_plugin.sh ${PLUGIN_ROOT} --sdk ${SDK}"
