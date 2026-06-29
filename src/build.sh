#!/usr/bin/env bash
#
# RelayKit — one-click build & test script
#
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${SCRIPT_DIR}/build"

# Colors
RED='\033[0;31m'
GREEN='\033[0;32m'
CYAN='\033[0;36m'
NC='\033[0m' # No Color

echo -e "${CYAN}╔══════════════════════════════════════════╗${NC}"
echo -e "${CYAN}║        RelayKit Build & Test             ║${NC}"
echo -e "${CYAN}╚══════════════════════════════════════════╝${NC}"
echo ""

# ── Step 0: Check prerequisites ──────────────────
echo -e "${CYAN}[0/4] Checking prerequisites...${NC}"

MISSING=""
command -v cmake >/dev/null 2>&1 || { MISSING="$MISSING cmake"; }
command -v g++ >/dev/null 2>&1   || { MISSING="$MISSING g++"; }

# Check for asio and sqlite3 headers
if [ ! -f /usr/include/asio.hpp ]; then
    MISSING="$MISSING libasio-dev"
fi
if [ ! -f /usr/include/sqlite3.h ]; then
    MISSING="$MISSING libsqlite3-dev"
fi

if [ -n "$MISSING" ]; then
    echo -e "${RED}Missing:$MISSING${NC}"
    echo -e "${RED}Install: sudo apt install cmake g++ libasio-dev libsqlite3-dev${NC}"
    exit 1
fi

echo "  ✓ cmake:      $(cmake --version | head -1)"
echo "  ✓ compiler:   $(g++ --version | head -1)"
echo "  ✓ asio:       $(grep -oP 'ASIO_VERSION\s+\K.*' /usr/include/asio/version.hpp 2>/dev/null || echo 'found')"
echo "  ✓ sqlite3:    $(sqlite3 --version 2>/dev/null || echo 'found')"

# ── Configure ────────────────────────────────────
echo ""
echo -e "${CYAN}[1/4] Configuring with CMake...${NC}"

cmake -S "${SCRIPT_DIR}" -B "${BUILD_DIR}" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON

echo ""
echo -e "${GREEN}  ✓ Configuration complete${NC}"

# ── Build ────────────────────────────────────────
echo ""
echo -e "${CYAN}[3/4] Building...${NC}"

cmake --build "${BUILD_DIR}" --parallel "$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)"

echo ""
echo -e "${GREEN}  ✓ Build complete${NC}"

# ── Run tests ────────────────────────────────────
echo ""
echo -e "${CYAN}[4/4] Running tests...${NC}"

if [ -f "${BUILD_DIR}/simple_relay" ]; then
    echo ""
    "${BUILD_DIR}/simple_relay"
    echo ""
    echo -e "${GREEN}  ✓ All tests passed${NC}"
else
    echo -e "${RED}  ✗ Test binary not found at ${BUILD_DIR}/simple_relay${NC}"
    exit 1
fi

# ── Summary ──────────────────────────────────────
echo ""
echo -e "${CYAN}╔══════════════════════════════════════════╗${NC}"
echo -e "${CYAN}║           All done!                      ║${NC}"
echo -e "${CYAN}╚══════════════════════════════════════════╝${NC}"
echo ""
echo "  Build:  ${BUILD_DIR}"
echo "  Binary: ${BUILD_DIR}/simple_relay"
echo ""
echo "  To rebuild later:"
echo "    cd ${BUILD_DIR} && make -j\$(nproc)"
echo ""
