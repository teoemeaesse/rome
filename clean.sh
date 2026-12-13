#!/bin/bash
set -euo pipefail

GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m'

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

remove_path() {
    local path="$1"

    if [ -e "$path" ] || [ -L "$path" ]; then
        echo -e "${GREEN}Removing ${path}...${NC}"
        rm -rf "$path"
    else
        echo -e "${YELLOW}${path} does not exist. Skipping...${NC}"
    fi
}

echo -e "${GREEN}Cleaning generated build artifacts...${NC}"

remove_path "build"
remove_path "dist"
remove_path "sdk"
remove_path ".last_build"

remove_path "core/build"
remove_path "core/bin"
remove_path "core/.cache"

remove_path "sandbox/build"
remove_path "sandbox/bin"
remove_path "sandbox/.cache"

shopt -s nullglob
for plugin_dir in engine/plugins/*/; do
    remove_path "${plugin_dir}build"
    remove_path "${plugin_dir}bin"
    remove_path "${plugin_dir}.cache"
done
shopt -u nullglob

echo -e "${GREEN}Clean script completed.${NC}"
