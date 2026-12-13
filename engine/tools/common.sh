GREEN='\033[0;32m'
RED='\033[0;31m'
YELLOW='\033[0;33m'
NC='\033[0m'

TOOLS_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

if [ "$(uname -s)" = "Darwin" ]; then
    LIBRARY_EXTENSION="dylib"
    RPATH_ORIGIN="@loader_path"
else
    LIBRARY_EXTENSION="so"
    RPATH_ORIGIN='$ORIGIN'
fi

fail() {
    echo -e "${RED}$1${NC}" >&2
    exit 1
}

require_command() {
    if ! command -v "$1" >/dev/null 2>&1; then
        fail "Required command not found: $1"
    fi
}

resolve_dir() {
    [ -d "$1" ] || return 1
    (cd "$1" && pwd)
}

resolve_sdk() {
    local sdk="${1:-${TOOLS_DIR}/..}"

    if [ ! -f "${sdk}/lib/cmake/core/coreConfig.cmake" ]; then
        fail "No SDK found at ${sdk}. Pass --sdk <path> to a built SDK or core package."
    fi

    resolve_dir "$sdk"
}

use_ninja() {
    if command -v ninja >/dev/null 2>&1; then
        export CMAKE_GENERATOR=Ninja
    fi
}

cpu_count() {
    getconf _NPROCESSORS_ONLN
}
