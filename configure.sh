#!/bin/bash
set -euo pipefail

GREEN='\033[0;32m'
NC='\033[0m'

cd "$(dirname "${BASH_SOURCE[0]}")"

echo -e "${GREEN}Fetching submodules...${NC}"
git submodule update --init --recursive

if [ "$(uname -s)" = "Darwin" ]; then
    echo -e "${GREEN}Building SDL...${NC}"
    cmake -S core/lib/SDL -B core/lib/SDL/build -DCMAKE_BUILD_TYPE=Release -DSDL_STATIC=ON -DSDL_SHARED=OFF
    cmake --build core/lib/SDL/build --parallel
fi

echo -e "${GREEN}Done!${NC}"
