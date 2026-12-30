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
    echo "  --filter <regex>        Run only the tests that match (implies --tests)"
    echo "  --coverage              Report how much of core the tests cover, needs Clang (implies --tests)"
    echo "  --sanitize              Build with address and undefined behaviour sanitizers, without metrics (Debug only)"
    echo "  --no-metrics            Build without RM_METRICS"
    echo "  --fresh                 Delete the build folder before configuring"
    echo "  --install, -i           Install core package after build"
    echo "  --prefix <path>         Install prefix (default: ../dist)"
    echo "  --help, -h              Show this help"
}

# Runs an LLVM tool, which macOS only provides through xcrun
llvm() {
    if command -v xcrun >/dev/null 2>&1; then
        xcrun "$@"
    else
        "$@"
    fi
}

report_coverage() {
    local profile="${COVERAGE_DIR}/tests.profdata"
    local log="${COVERAGE_DIR}/llvm-cov.log"
    local arguments=("${BUILD_DIR}/tests/core_tests" -object "$(ls "${BUILD_DIR}"/libcore.*)"
        -instr-profile="${profile}" "${PWD}/src" "${PWD}/include")

    echo -e "${GREEN}Measuring coverage...${NC}"
    llvm llvm-profdata merge -sparse "${COVERAGE_DIR}"/profiles/*.profraw -o "${profile}"
    # Logged because unused inline functions always cause a "mismatched data" warning
    if ! { llvm llvm-cov show "${arguments[@]}" -format=html -output-dir="${COVERAGE_DIR}/report" &&
        llvm llvm-cov report "${arguments[@]}" |
        awk '/^TOTAL/ { print "Functions covered: " $7 "\nLines covered: " $10 }'; } 2> "${log}"; then
        cat "${log}" >&2
        exit 1
    fi
    echo "Report: ${COVERAGE_DIR}/report/index.html"
}

BUILD_TYPE="Debug"
BUILD_TESTS="OFF"
TEST_FILTER=""
ENABLE_METRICS="ON"
ENABLE_SANITIZERS="OFF"
ENABLE_COVERAGE="OFF"
FRESH=0
DO_INSTALL=0
INSTALL_PREFIX="../dist"

while [ $# -gt 0 ]; do
    case "$1" in
        --release|-f) BUILD_TYPE="Release"; shift ;;
        --tests|-t)   BUILD_TESTS="ON"; shift ;;
        --filter)
            shift
            if [ -z "${1:-}" ]; then
                echo -e "${RED}--filter requires a regex.${NC}"
                exit 1
            fi
            BUILD_TESTS="ON"
            TEST_FILTER="$1"
            shift
            ;;
        --coverage)   BUILD_TESTS="ON"; ENABLE_COVERAGE="ON"; shift ;;
        --sanitize)   ENABLE_SANITIZERS="ON"; ENABLE_METRICS="OFF"; shift ;;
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

if [ "${ENABLE_SANITIZERS}" = "ON" ] && [ "${BUILD_TYPE}" = "Release" ]; then
    echo -e "${RED}--sanitize can't be used with --release.${NC}"
    exit 1
fi

if [ "${ENABLE_COVERAGE}" = "ON" ] && [ "${ENABLE_SANITIZERS}" = "ON" ]; then
    echo -e "${RED}--coverage can't be used with --sanitize.${NC}"
    exit 1
fi

if command -v ninja >/dev/null 2>&1; then
    export CMAKE_GENERATOR=Ninja
fi

BUILD_DIR="build"
if [ "${BUILD_TESTS}" = "ON" ]; then
    BUILD_DIR="build/tests"
    if [ "${ENABLE_SANITIZERS}" = "ON" ]; then
        BUILD_DIR="build/tests-sanitize"
    elif [ "${ENABLE_COVERAGE}" = "ON" ]; then
        BUILD_DIR="build/tests-coverage"
    fi
fi

if [ $FRESH -eq 1 ]; then
    echo -e "${GREEN}Removing ${BUILD_DIR}/ (fresh configure)...${NC}"
    rm -rf "${BUILD_DIR}"
fi

echo -e "${GREEN}Configuring (type=${BUILD_TYPE}, tests=${BUILD_TESTS}, metrics=${ENABLE_METRICS}, sanitizers=${ENABLE_SANITIZERS}, coverage=${ENABLE_COVERAGE})...${NC}"
cmake -S . -B "${BUILD_DIR}" \
    -DCMAKE_BUILD_TYPE="${BUILD_TYPE}" \
    -DBUILD_TESTS="${BUILD_TESTS}" \
    -DENABLE_METRICS="${ENABLE_METRICS}" \
    -DENABLE_SANITIZERS="${ENABLE_SANITIZERS}" \
    -DENABLE_COVERAGE="${ENABLE_COVERAGE}" \
    -DCMAKE_INSTALL_MESSAGE=NEVER \
    -DCMAKE_INSTALL_LIBDIR=lib \
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON

echo -e "${GREEN}Building...${NC}"
cmake --build "${BUILD_DIR}" --parallel "$(getconf _NPROCESSORS_ONLN)"

if [ "${BUILD_TESTS}" = "ON" ]; then
    COVERAGE_DIR="${PWD}/${BUILD_DIR}/coverage"
    if [ "${ENABLE_COVERAGE}" = "ON" ]; then
        rm -rf "${COVERAGE_DIR}"
        export LLVM_PROFILE_FILE="${COVERAGE_DIR}/profiles/%p-%m.profraw"
    fi

    echo -e "${GREEN}Running tests...${NC}"
    TEST_STATUS=0
    ctest --test-dir "${BUILD_DIR}" --output-on-failure --no-tests=error \
        --parallel "$(getconf _NPROCESSORS_ONLN)" ${TEST_FILTER:+-R "${TEST_FILTER}"} || TEST_STATUS=$?

    if [ "${ENABLE_COVERAGE}" = "ON" ]; then
        report_coverage
    fi
    [ $TEST_STATUS -eq 0 ] || exit $TEST_STATUS
fi

if [ $DO_INSTALL -eq 1 ]; then
    echo -e "${GREEN}Installing core to ${INSTALL_PREFIX}...${NC}"
    cmake --install "${BUILD_DIR}" --prefix "${INSTALL_PREFIX}"
fi

echo -e "${GREEN}Done.${NC}"
