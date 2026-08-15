#!/usr/bin/env bash
# Serve the built WebAssembly 2D demo over HTTP.
#
# Usage: scripts/serve-web.sh [port] [build-dir]
#
# Serves the examples output directory so mapgenq_demo_2d.html and its
# .wasm/.js siblings are reachable. Open http://localhost:<port>/mapgenq_demo_2d.html
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PORT="${1:-8000}"
BUILD_DIR="${2:-${REPO_ROOT}/build-web}"
SERVE_DIR="${BUILD_DIR}/examples"

if [ ! -f "${SERVE_DIR}/mapgenq_demo_2d.html" ]; then
    echo "error: ${SERVE_DIR}/mapgenq_demo_2d.html not found" >&2
    echo "       run scripts/build-web.sh first" >&2
    exit 1
fi

echo "==> serving ${SERVE_DIR} on http://localhost:${PORT}"
echo "==> open http://localhost:${PORT}/mapgenq_demo_2d.html"
exec python3 -m http.server "${PORT}" --directory "${SERVE_DIR}"
