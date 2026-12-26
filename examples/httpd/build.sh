#!/bin/sh
# build.sh: probe system capabilities and build the httpd variants.
# Base HTTP/1.1 (httpd_h1) has no external protocol library dependency.
set -u
cd "$(dirname "$0")"
ROOT=$(pwd)
if [ -z "${CRAFT:-}" ]; then
    if [ -x "$ROOT/../../compiler/build/release/craft" ]; then
        CRAFT="$ROOT/../../compiler/build/release/craft"
    else
        CRAFT="$ROOT/../../compiler/build/craft"
    fi
fi
if [ ! -x "$CRAFT" ]; then
    echo "build.sh: missing craft at $CRAFT (run: make -C compiler release)" >&2
    exit 2
fi
TARGET=linux-x86_64
case "$(uname -m)" in
  aarch64|arm64) TARGET=linux-aarch64 ;;
esac
JOBS=$(nproc 2>/dev/null || echo 4)
BASE_FLAGS="--target $TARGET -I . -j $JOBS --gc-binding=boehm --thread-binding=posix"
#rm -rf build
mkdir -p build/h1_build build/h1_sci

have_pkg() {
    pkg-config --exists "$1" 2>/dev/null
}
pkg_libs() {
    pkg-config --libs "$@" 2>/dev/null
}
ld_flags_from() {
    out=""
    for tok in $1; do
        case "$tok" in
          -l*|-L*) out="$out --ld-flag=$tok" ;;
        esac
    done
    printf '%s' "$out"
}
cc_flags_from() {
    out=""
    for tok in $1; do
        case "$tok" in
          -I*|-D*|-U*) out="$out --cc-flag=$tok" ;;
        esac
    done
    printf '%s' "$out"
}

echo "== Craft httpd capability report =="
printf 'craft: %s\n' "$("$CRAFT" --version 2>/dev/null | head -1)"
printf 'target: %s\n' "$TARGET"

# ---- base HTTP/1.1 (always) ----
echo "-- building httpd_h1 (no external protocol libraries) --"
if time "$CRAFT" build $BASE_FLAGS --out-dir build/h1_build --sci-dir build/h1_sci \
       main.craft -o build/httpd_h1 >build/h1.log 2>&1; then
    echo "httpd_h1: built build/httpd_h1"
else
    echo "httpd_h1: BUILD FAILED (see build/h1.log)" >&2
    tail -30 build/h1.log >&2
    exit 1
fi

# ---- TLS + HTTP/2 ----
HAVE_SSL=0
have_pkg openssl && HAVE_SSL=1
HAVE_H2=0
have_pkg libnghttp2 && HAVE_H2=1
if [ "$HAVE_SSL" = 1 ] && [ "$HAVE_H2" = 1 ]; then
    LD_TLS_H2=$(ld_flags_from "$(pkg_libs openssl libnghttp2)")
    CC_TLS_H2=$(cc_flags_from "$(pkg-config --cflags openssl libnghttp2 2>/dev/null)")
    echo "-- building httpd_tls_h2 (OpenSSL + nghttp2) --"
    mkdir -p build/tls_build build/tls_sci
    if time "$CRAFT" build $BASE_FLAGS $CC_TLS_H2 $LD_TLS_H2 --out-dir build/tls_build \
           --sci-dir build/tls_sci main_tls_h2.craft -o build/httpd_tls_h2 \
           >build/tls_h2.log 2>&1; then
        echo "httpd_tls_h2: built build/httpd_tls_h2"
    else
        echo "httpd_tls_h2: BUILD FAILED (see build/tls_h2.log)" >&2
        tail -30 build/tls_h2.log >&2
    fi
else
    echo "httpd_tls_h2: unavailable (need pkg-config openssl + libnghttp2)"
fi

# ---- HTTP/3 (ngtcp2 + nghttp3 + OpenSSL) ----
HAVE_NGTCP2=0
have_pkg libngtcp2 && HAVE_NGTCP2=1
HAVE_NGHTTP3=0
have_pkg libnghttp3 && HAVE_NGHTTP3=1
if [ "$HAVE_SSL" = 1 ] && [ "$HAVE_NGTCP2" = 1 ] && [ "$HAVE_NGHTTP3" = 1 ]; then
    echo "httpd_h3: libraries present, but the HTTP/3 adapter is not implemented yet."
else
    echo "httpd_h3: unavailable (need pkg-config openssl + libngtcp2 + libnghttp3)"
fi

# ---- optional Brotli compression helper ----
HAVE_BR=0
have_pkg libbrotlienc && have_pkg libbrotlidec && have_pkg libbrotlicommon && HAVE_BR=1
if [ "$HAVE_BR" = 1 ]; then
    LD_BR=$(ld_flags_from "$(pkg_libs libbrotlienc libbrotlidec libbrotlicommon)")
    CC_BR=$(cc_flags_from "$(pkg-config --cflags libbrotlienc libbrotlidec libbrotlicommon 2>/dev/null)")
    mkdir -p build/br_build build/br_sci
    if "$CRAFT" build $BASE_FLAGS $CC_BR $LD_BR --out-dir build/br_build \
           --sci-dir build/br_sci tests/brotli_selftest.craft -o build/brotli_selftest \
           >build/brotli.log 2>&1; then
        echo "brotli: built build/brotli_selftest"
    else
        echo "brotli: BUILD FAILED (see build/brotli.log)" >&2
        tail -20 build/brotli.log >&2
    fi
else
    echo "brotli: unavailable (need pkg-config libbrotlienc/libbrotlidec/libbrotlicommon)"
fi

# ---- client/test tool capabilities ----
if command -v curl >/dev/null 2>&1; then
    FEAT=$(curl --version 2>/dev/null | grep -E '^Features:' | head -1)
    echo "curl: $(curl --version 2>/dev/null | head -1)"
    case "$FEAT" in
      *HTTP2*) echo "curl http2: yes" ;;
      *) echo "curl http2: no" ;;
    esac
    case "$FEAT" in
      *HTTP3*) echo "curl http3: yes" ;;
      *) echo "curl http3: no" ;;
    esac
else
    echo "curl: unavailable"
fi
if command -v openssl >/dev/null 2>&1; then
    echo "openssl: $(openssl version 2>/dev/null)"
else
    echo "openssl: unavailable"
fi
for tool in nghttp ngtcp2-client; do
    if command -v "$tool" >/dev/null 2>&1; then
        echo "$tool: available"
    else
        echo "$tool: unavailable"
    fi
done
echo "== capability report complete =="
