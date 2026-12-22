#!/bin/sh
# HTTP/1.1 conformance: curl + raw scripted sockets against build/httpd_h1.
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/.." && pwd)
BIN="$ROOT/build/httpd_h1"
[ -x "$BIN" ] || { echo "FAIL: missing $BIN (run: sh build.sh)" >&2; exit 2; }
TMP=$(mktemp -d "${TMPDIR:-/tmp}/httpd-h1.XXXXXX") || exit 2
PID=""
cleanup() {
    if [ -n "$PID" ] && kill -0 "$PID" 2>/dev/null; then kill -TERM "$PID" 2>/dev/null; fi
    rm -rf "$TMP"
}
trap cleanup EXIT HUP INT TERM
FAILS=0
ok() { printf 'PASS %s\n' "$1"; }
bad() { printf 'FAIL %s: %s\n' "$1" "$2" >&2; FAILS=$((FAILS+1)); }

mkdir -p "$TMP/root/sub"
printf 'hello static\n' > "$TMP/root/hello.txt"
printf 'sub file\n' > "$TMP/root/sub/a.txt"
printf '<html>index</html>\n' > "$TMP/root/index.html"

"$BIN" --port 0 --root "$TMP/root" --workers 4 --timeout 1000 --request-timeout 500 \
    --config "$ROOT/tests/dynamic_config.json" --log >"$TMP/out" 2>"$TMP/err" &
PID=$!
PORT=""
i=0
while [ $i -lt 100 ]; do
    PORT=$(sed -n 's/.*:\([0-9][0-9]*\) workers.*/\1/p' "$TMP/out" 2>/dev/null | head -1)
    [ -n "$PORT" ] && break
    sleep 0.05
    i=$((i+1))
done
[ -n "$PORT" ] || { echo "FAIL: server did not start" >&2; cat "$TMP/out" "$TMP/err" >&2; exit 1; }
BASE="http://127.0.0.1:$PORT"

# --- basic GET/HEAD ---
BODY=$(curl -sS --max-time 5 "$BASE/")
[ "$BODY" = "hello from craft httpd" ] && ok "get-root" || bad "get-root" "body=$BODY"
HDR=$(curl -sS --max-time 5 -I "$BASE/")
printf '%s' "$HDR" | grep -q '^HTTP/1.1 200 OK' && printf '%s' "$HDR" | grep -qi '^Content-Length: 23' && ok "head-root" || bad "head-root" "$HDR"
printf '%s' "$HDR" | grep -q 'hello from craft' && bad "head-no-body" "body present" || ok "head-no-body"

# --- path params, JSON API ---
BODY=$(curl -sS --max-time 5 "$BASE/hello/Ada")
[ "$BODY" = '{"message":"hello, Ada"}' ] && ok "path-param" || bad "path-param" "$BODY"
BODY=$(curl -sS --max-time 5 -X POST -d '{"values":[1,2,3]}' "$BASE/api/sum")
[ "$BODY" = '{"sum":6,"count":3}' ] && ok "api-sum" || bad "api-sum" "$BODY"
BODY=$(curl -sS --max-time 5 -X POST -d '{"k":[1,2]}' "$BASE/api/echo")
[ "$BODY" = '{"k":[1,2]}' ] && ok "api-echo" || bad "api-echo" "$BODY"
CODE=$(curl -sS --max-time 5 -o /dev/null -w '%{http_code}' -X POST -d 'not json' "$BASE/api/echo")
[ "$CODE" = "400" ] && ok "api-bad-json" || bad "api-bad-json" "code=$CODE"

# --- dynamic app routes ---
BODY=$(curl -sS --max-time 5 "$BASE/dyn/info?x=1")
printf '%s' "$BODY" | grep -q '"dynamic":true' && printf '%s' "$BODY" | grep -q '"query":"x=1"' && ok "dyn-info" || bad "dyn-info" "$BODY"
BODY=$(curl -sS --max-time 5 -X POST -d '{"d":1}' "$BASE/dyn/echo")
[ "$BODY" = '{"d":1}' ] && ok "dyn-echo" || bad "dyn-echo" "$BODY"

# --- static files, ETag/304, traversal ---
BODY=$(curl -sS --max-time 5 "$BASE/static/hello.txt")
[ "$BODY" = "hello static" ] && ok "static-get" || bad "static-get" "$BODY"
BODY=$(curl -sS --max-time 5 "$BASE/static/sub/a.txt")
[ "$BODY" = "sub file" ] && ok "static-sub" || bad "static-sub" "$BODY"
ETAG=$(curl -sS --max-time 5 -D - -o /dev/null "$BASE/static/hello.txt" | tr -d '\r' | sed -n 's/^ETag: //p')
[ -n "$ETAG" ] || bad "static-etag" "no ETag"
CODE=$(curl -sS --max-time 5 -o /dev/null -w '%{http_code}' -H "If-None-Match: $ETAG" "$BASE/static/hello.txt")
[ "$CODE" = "304" ] && ok "static-304" || bad "static-304" "code=$CODE"
CODE=$(curl -sS --max-time 5 --path-as-is -o /dev/null -w '%{http_code}' "$BASE/static/../hello.txt")
[ "$CODE" = "403" ] && ok "static-traversal" || bad "static-traversal" "code=$CODE"
CODE=$(curl -sS --max-time 5 --path-as-is -o /dev/null -w '%{http_code}' "$BASE/static/%2e%2e/hello.txt")
[ "$CODE" = "403" ] && ok "static-traversal-encoded" || bad "static-traversal-encoded" "code=$CODE"

# --- 404/405/500/chunked ---
CODE=$(curl -sS --max-time 5 -o /dev/null -w '%{http_code}' "$BASE/nope")
[ "$CODE" = "404" ] && ok "404" || bad "404" "code=$CODE"
OUT=$(curl -sS --max-time 5 -i -X POST -d '' "$BASE/")
printf '%s' "$OUT" | grep -q '^HTTP/1.1 405' && printf '%s' "$OUT" | grep -qi '^Allow: GET' && ok "405-allow" || bad "405-allow" "$OUT"
CODE=$(curl -sS --max-time 5 -o /dev/null -w '%{http_code}' "$BASE/error")
[ "$CODE" = "500" ] && ok "500" || bad "500" "code=$CODE"
BODY=$(curl -sS --max-time 5 "$BASE/chunked")
[ "$BODY" = "chunk-one;chunk-two;chunk-three" ] && ok "chunked-response" || bad "chunked-response" "$BODY"
BODY=$(curl -sS --max-time 5 -X POST -d 'echo-body' "$BASE/echo")
[ "$BODY" = "echo-body" ] && ok "post-echo" || bad "post-echo" "$BODY"

# --- metrics ---
BODY=$(curl -sS --max-time 5 "$BASE/metrics")
printf '%s' "$BODY" | grep -q '"requests_total"' && ok "metrics" || bad "metrics" "$BODY"

# --- timeout/cancel ---
T0=$(date +%s)
CODE=$(curl -sS --max-time 5 -o /dev/null -w '%{http_code}' "$BASE/slow?ms=2000")
T1=$(date +%s)
[ "$CODE" = "504" ] && [ $((T1 - T0)) -le 2 ] && ok "request-timeout" || bad "request-timeout" "code=$CODE elapsed=$((T1-T0))"

# --- raw socket tests: keep-alive, chunked request, malformed, limits ---
if python3 - "$PORT" <<'PY'
import socket, sys
port = int(sys.argv[1])
def conn():
    s = socket.create_connection(('127.0.0.1', port), timeout=4)
    s.settimeout(4)
    return s
def recv_all(s):
    out = b''
    while True:
        b = s.recv(4096)
        if not b: break
        out += b
    return out
def recv_headers(s):
    out = b''
    while b'\r\n\r\n' not in out:
        b = s.recv(4096)
        if not b: break
        out += b
    return out
fails = []
# keep-alive: two requests on one connection
s = conn()
s.sendall(b'GET / HTTP/1.1\r\nHost: x\r\n\r\n')
d1 = recv_headers(s)
s.sendall(b'GET /hello/Bob HTTP/1.1\r\nHost: x\r\nConnection: close\r\n\r\n')
d2 = recv_all(s)
s.close()
if b'200 OK' not in d1 or b'Connection: keep-alive' not in d1 or b'200 OK' not in d2 or b'Connection: close' not in d2:
    fails.append('keepalive')
# chunked request
s = conn()
s.sendall(b'POST /echo HTTP/1.1\r\nHost: x\r\nTransfer-Encoding: chunked\r\nConnection: close\r\n\r\n5\r\nhello\r\n6\r\n world\r\n0\r\n\r\n')
d = recv_all(s); s.close()
if b'hello world' not in d:
    fails.append('chunked-request')
# conflicting framing
s = conn()
s.sendall(b'POST /echo HTTP/1.1\r\nHost: x\r\nContent-Length: 3\r\nTransfer-Encoding: chunked\r\n\r\n0\r\n\r\n')
d = recv_headers(s); s.close()
if b'400 Bad Request' not in d:
    fails.append('conflicting-framing')
# duplicate content-length
s = conn()
s.sendall(b'POST /echo HTTP/1.1\r\nHost: x\r\nContent-Length: 1\r\nContent-Length: 1\r\n\r\nx')
d = recv_headers(s); s.close()
if b'400 Bad Request' not in d:
    fails.append('duplicate-content-length')
# header too large
s = conn()
s.sendall(b'GET / HTTP/1.1\r\nHost: x\r\nX: ' + b'a' * 20000 + b'\r\n\r\n')
d = recv_headers(s); s.close()
if b'431' not in d and b'400' not in d:
    fails.append('header-too-large')
# bad version
s = conn()
s.sendall(b'GET / HTTP/9.9\r\nHost: x\r\n\r\n')
d = recv_headers(s); s.close()
if b'400' not in d:
    fails.append('bad-version')
# 100-continue
s = conn()
s.sendall(b'POST /echo HTTP/1.1\r\nHost: x\r\nExpect: 100-continue\r\nContent-Length: 4\r\nConnection: close\r\n\r\n')
d = recv_headers(s)
if b'100 Continue' not in d:
    fails.append('100-continue')
s.sendall(b'test')
d2 = recv_all(s); s.close()
if b'test' not in d2:
    fails.append('100-continue-body')
if fails:
    print('RAWFAILS ' + ','.join(fails))
    sys.exit(1)
print('RAWOK')
PY
then ok "raw-sockets"; else bad "raw-sockets" "see above"; fi

# --- concurrency ---
CONC_FAIL=0
CPIDS=""
for i in $(seq 1 20); do
    (curl -sS --max-time 5 "$BASE/hello/C$i" | grep -q '"hello, C' || echo bad) > "$TMP/c$i" &
    CPIDS="$CPIDS $!"
done
for p in $CPIDS; do wait "$p"; done
for i in $(seq 1 20); do
    [ -s "$TMP/c$i" ] && CONC_FAIL=1
done
[ "$CONC_FAIL" = 0 ] && ok "concurrency-20" || bad "concurrency-20" "some requests failed"

# --- graceful shutdown (SIGTERM) ---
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
    echo "HTTP/1.1 suite: $FAILS failure(s)" >&2
    exit 1
fi
echo "HTTP/1.1 suite: all checks passed"
