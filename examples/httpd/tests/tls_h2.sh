#!/bin/sh
# TLS + HTTP/2 conformance using curl and openssl s_client.
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/.." && pwd)
BIN="$ROOT/build/httpd_tls_h2"
[ -x "$BIN" ] || { echo "FAIL: missing $BIN (run: sh build.sh)" >&2; exit 2; }
command -v openssl >/dev/null 2>&1 || { echo "SKIP tls_h2: openssl not found"; exit 0; }
command -v curl >/dev/null 2>&1 || { echo "SKIP tls_h2: curl not found"; exit 0; }
TMP=$(mktemp -d "${TMPDIR:-/tmp}/httpd-tls.XXXXXX") || exit 2
PID=""
cleanup() {
    if [ -n "$PID" ] && kill -0 "$PID" 2>/dev/null; then kill -TERM "$PID" 2>/dev/null; fi
    rm -rf "$TMP"
}
trap cleanup EXIT HUP INT TERM
FAILS=0
ok() { printf 'PASS %s\n' "$1"; }
bad() { printf 'FAIL %s: %s\n' "$1" "$2" >&2; FAILS=$((FAILS+1)); }

mkdir -p "$TMP/root"
printf 'tls static file\n' > "$TMP/root/a.txt"
openssl req -x509 -newkey rsa:2048 -nodes -keyout "$TMP/key.pem" -out "$TMP/cert.pem" \
    -days 1 -subj '/CN=localhost' >/dev/null 2>&1 || { echo "FAIL: openssl cert generation" >&2; exit 2; }

"$BIN" --port 0 --root "$TMP/root" --workers 2 --tls-cert "$TMP/cert.pem" \
    --tls-key "$TMP/key.pem" --alpn h2,http/1.1 --h2 --timeout 1000 \
    --request-timeout 1000 --log >"$TMP/out" 2>"$TMP/err" &
PID=$!
PORT=""
i=0
while [ $i -lt 100 ]; do
    PORT=$(sed -n 's/.*:\([0-9][0-9]*\) tls.*/\1/p' "$TMP/out" 2>/dev/null | head -1)
    [ -n "$PORT" ] && break
    sleep 0.05
    i=$((i+1))
done
[ -n "$PORT" ] || { echo "FAIL: TLS server did not start" >&2; cat "$TMP/out" "$TMP/err" >&2; exit 1; }
BASE="https://127.0.0.1:$PORT"

# TLS 1.2 and 1.3 over HTTP/1.1
for v in tlsv1.2 tlsv1.3; do
    OUT=$(curl -skS --max-time 5 --http1.1 --$v "$BASE/" 2>&1)
    [ "$OUT" = "hello from craft httpd" ] && ok "tls-$v-h1" || bad "tls-$v-h1" "$OUT"
done

# ALPN selection
H2ALPN=$(printf '' | timeout 5 openssl s_client -connect "127.0.0.1:$PORT" -alpn 'h2' -tls1_3 2>/dev/null | grep 'ALPN protocol:' | head -1)
printf '%s' "$H2ALPN" | grep -q 'ALPN protocol: h2' && ok "alpn-h2" || bad "alpn-h2" "$H2ALPN"
H1ALPN=$(printf '' | timeout 5 openssl s_client -connect "127.0.0.1:$PORT" -alpn 'http/1.1' -tls1_3 2>/dev/null | grep 'ALPN protocol:' | head -1)
printf '%s' "$H1ALPN" | grep -q 'ALPN protocol: http/1.1' && ok "alpn-h1" || bad "alpn-h1" "$H1ALPN"
TLS12=$(printf '' | timeout 5 openssl s_client -connect "127.0.0.1:$PORT" -tls1_2 2>/dev/null | grep 'Protocol  :' | head -1)
printf '%s' "$TLS12" | grep -q 'TLSv1.2' && ok "tls1.2-handshake" || bad "tls1.2-handshake" "$TLS12"

# HTTP/2 requests (assert curl actually negotiated HTTP/2)
V=$(curl -skS --max-time 5 --http2 -o "$TMP/h2body" -w '%{http_version}' "$BASE/")
[ "$V" = "2" ] && [ "$(cat "$TMP/h2body")" = "hello from craft httpd" ] && ok "h2-get" || bad "h2-get" "version=$V body=$(cat "$TMP/h2body")"
BODY=$(curl -skS --max-time 5 --http2 -X POST -d '{"values":[7,8,9]}' "$BASE/api/sum")
[ "$BODY" = '{"sum":24,"count":3}' ] && ok "h2-post-json" || bad "h2-post-json" "$BODY"
BODY=$(curl -skS --max-time 5 --http2 "$BASE/static/a.txt")
[ "$BODY" = "tls static file" ] && ok "h2-static" || bad "h2-static" "$BODY"
V=$(curl -skS --max-time 5 --http2 -I "$BASE/" -o "$TMP/h2head" -w '%{http_version}')
[ "$V" = "2" ] && grep -q 'HTTP/2 200' "$TMP/h2head" && ok "h2-head" || bad "h2-head" "$V $(cat "$TMP/h2head")"

# HTTP/2 upload exercising flow control / DATA frames
head -c 32768 /dev/zero | tr '\0' 'a' > "$TMP/upload.bin"
V=$(curl -skS --max-time 8 --http2 -X POST --data-binary "@$TMP/upload.bin" "$BASE/echo" -o "$TMP/echo.bin" -w '%{http_version}')
cmp -s "$TMP/upload.bin" "$TMP/echo.bin" && [ "$V" = "2" ] && ok "h2-upload-32k" || bad "h2-upload-32k" "version=$V"

# Parallel HTTP/2 requests (curl may multiplex on one connection)
curl -skS --max-time 8 --http2 --parallel --parallel-max 4 \
    -o "$TMP/m1" "$BASE/hello/M1" -o "$TMP/m2" "$BASE/hello/M2" \
    -o "$TMP/m3" "$BASE/hello/M3" -o "$TMP/m4" "$BASE/hello/M4"
if grep -q 'hello, M1' "$TMP/m1" && grep -q 'hello, M2' "$TMP/m2" && grep -q 'hello, M3' "$TMP/m3" && grep -q 'hello, M4' "$TMP/m4"; then
    ok "h2-parallel"
else
    bad "h2-parallel" "missing response"
fi

# Plaintext to the TLS port must not produce an HTTP response.
if python3 - "$PORT" <<'PY'
import socket, sys
port = int(sys.argv[1])
s = socket.create_connection(('127.0.0.1', port), timeout=3)
s.settimeout(2)
s.sendall(b'GET / HTTP/1.1\r\nHost: x\r\n\r\n')
try:
    data = s.recv(1024)
except Exception:
    data = b''
s.close()
if b'200 OK' in data or b'hello from craft' in data:
    sys.exit(1)
PY
then ok "tls-rejects-plaintext"; else bad "tls-rejects-plaintext" "got HTTP over plaintext"; fi

# Bad certificate/key configuration must fail cleanly.
if "$BIN" --port 0 --tls-cert "$TMP/missing.pem" --tls-key "$TMP/missing.key" >/dev/null 2>"$TMP/badcfg"; then
    bad "bad-cert-config" "server unexpectedly started"
else
    ok "bad-cert-config"
fi

# Graceful shutdown.
kill -TERM "$PID"
i=0
while [ $i -lt 100 ] && kill -0 "$PID" 2>/dev/null; do sleep 0.05; i=$((i+1)); done
if kill -0 "$PID" 2>/dev/null; then
    bad "graceful-shutdown" "process did not exit"
    kill -KILL "$PID" 2>/dev/null
else
    wait "$PID"; RC=$?
    grep -q 'httpd: shutdown complete' "$TMP/out" && [ "$RC" = 0 ] && ok "graceful-shutdown" || bad "graceful-shutdown" "rc=$RC"
fi
PID=""

if [ "$FAILS" -ne 0 ]; then
    echo "TLS/HTTP2 suite: $FAILS failure(s)" >&2
    tail -20 "$TMP/err" >&2 || true
    exit 1
fi
echo "TLS/HTTP2 suite: all checks passed"
