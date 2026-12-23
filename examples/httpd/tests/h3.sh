#!/bin/sh
# HTTP/3 capability test. The H3 variant is capability-gated: if the adapter
# has not been built, record an explicit skip with the exact probe command and
# output rather than a fake pass.
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/.." && pwd)
BIN="$ROOT/build/httpd_h3"
if [ ! -x "$BIN" ]; then
    echo "SKIP h3: build/httpd_h3 is not built"
    echo "probe command: pkg-config --modversion openssl libngtcp2 libnghttp3"
    echo "probe output:"
    pkg-config --modversion openssl libngtcp2 libnghttp3 2>&1 | sed 's/^/  /'
    echo "probe command: curl --version | head -1"
    echo "probe output:"
    curl --version 2>/dev/null | head -1 | sed 's/^/  /'
    echo "reason: the HTTP/3 adapter is not implemented yet; the compiler/cinclude"
    echo "        blockers are covered by the regression repros in repros/."
    exit 0
fi
command -v curl >/dev/null 2>&1 || { echo "SKIP h3: curl not found"; exit 0; }
if ! curl --version 2>/dev/null | grep -q HTTP3; then
    echo "SKIP h3: curl lacks HTTP/3 support"
    exit 0
fi
echo "FAIL h3: httpd_h3 test driver not implemented for a built variant" >&2
exit 1
