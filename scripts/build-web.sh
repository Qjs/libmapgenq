#!/usr/bin/env bash
# Build the 2D demo for WebAssembly via Emscripten.
#
# Usage: scripts/build-web.sh [build-dir]
#
# EMSDK may be set to point at an emsdk checkout; otherwise the default
# path below is used. The emsdk env is sourced automatically if emcmake
# is not already on PATH.
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${1:-${REPO_ROOT}/build-web}"
EMSDK="${EMSDK:-${HOME}/tools/emsdk}"

if ! command -v emcmake >/dev/null 2>&1; then
    if [ -f "${EMSDK}/emsdk_env.sh" ]; then
        # shellcheck disable=SC1091
        source "${EMSDK}/emsdk_env.sh" >/dev/null 2>&1
    else
        echo "error: emcmake not found and no emsdk at ${EMSDK}" >&2
        echo "       install emsdk or set EMSDK to your emsdk checkout" >&2
        exit 1
    fi
fi

# Ensure the vendored SDL3 submodule is present before configuring.
if [ ! -f "${REPO_ROOT}/third_party/SDL/CMakeLists.txt" ]; then
    echo "==> initializing SDL3 submodule"
    git -C "${REPO_ROOT}" submodule update --init --recursive
fi

echo "==> configuring (${BUILD_DIR})"
emcmake cmake -S "${REPO_ROOT}" -B "${BUILD_DIR}" -DMAPGENQ_BUILD_EXAMPLES=ON

echo "==> building"
cmake --build "${BUILD_DIR}" -j "$(nproc)"

echo "==> done: ${BUILD_DIR}/examples/mapgenq_demo_2d.html"
