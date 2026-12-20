#!/bin/sh
# Concurrency stress, timeout/cancel, metrics, and /shutdown graceful stop.
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/.." && pwd)
BIN="$ROOT/build/httpd_h1"
[ -x "$BIN" ] || { echo "FAIL: missing $BIN (run: sh build.sh)" >&2; exit 2; }
TMP=$(mktemp -d "${TMPDIR:-/tmp}/httpd-stress.XXXXXX") || exit 2
PID=""
cleanup() {
    if [ -n "$PID" ] && kill -0 "$PID" 2>/dev/null; then kill -TERM "$PID" 2>/dev/null; fi
    rm -rf "$TMP"
}
trap cleanup EXIT HUP INT TERM
mkdir -p "$TMP/root"
printf 'stress file\n' > "$TMP/root/f.txt"
"$BIN" --port 0 --root "$TMP/root" --workers 6 --max-connections 16 \
    --timeout 800 --request-timeout 300 >"$TMP/out" 2>"$TMP/err" &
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
if python3 - "$PORT" <<'PY'
import concurrent.futures, socket, sys, time
port = int(sys.argv[1])
def req(method, path, body=b'', timeout=4):
    s = socket.create_connection(('127.0.0.1', port), timeout=timeout)
    s.settimeout(timeout)
    hdr = f'{method} {path} HTTP/1.1\r\nHost: x\r\nConnection: close\r\nContent-Length: {len(body)}\r\n\r\n'.encode()
    s.sendall(hdr + body)
    data = b''
    while True:
        b = s.recv(4096)
        if not b: break
        data += b
    s.close()
    return data
def one(i):
    d = req('GET', f'/hello/S{i}')
    return b'200 OK' in d and f'hello, S{i}'.encode() in d
def slow(i):
    t0 = time.time()
    d = req('GET', '/slow?ms=1500')
    dt = time.time() - t0
    return b'504 Gateway Timeout' in d and dt < 1.5
with concurrent.futures.ThreadPoolExecutor(max_workers=12) as ex:
    results = list(ex.map(one, range(60)))
if not all(results):
    print('stress requests failed', results.count(False), file=sys.stderr)
    sys.exit(1)
with concurrent.futures.ThreadPoolExecutor(max_workers=6) as ex:
    sres = list(ex.map(slow, range(6)))
if not all(sres):
    print('timeout/cancel requests failed', sres, file=sys.stderr)
    sys.exit(1)
# Metrics should show zero active connections after requests finish.
time.sleep(0.2)
m = req('GET', '/metrics').split(b'\r\n\r\n', 1)[-1]
import re as _re
mm = _re.search(rb'"connections_active":([0-9]+)', m)
if not mm or int(mm.group(1)) > 1:
    print('active connections not drained:', m, file=sys.stderr)
    sys.exit(1)
if b'"requests_total":' not in m:
    print('metrics missing requests_total', file=sys.stderr)
    sys.exit(1)
# Graceful shutdown through the /shutdown endpoint.
d = req('POST', '/shutdown')
if b'200 OK' not in d:
    print('shutdown endpoint failed', file=sys.stderr)
    sys.exit(1)
print('STRESS_OK')
PY
then
    i=0
    while [ $i -lt 100 ] && kill -0 "$PID" 2>/dev/null; do sleep 0.05; i=$((i+1)); done
    if kill -0 "$PID" 2>/dev/null; then
        echo "FAIL stress: server did not shut down after /shutdown" >&2
        kill -KILL "$PID" 2>/dev/null
        exit 1
    fi
    wait "$PID"; RC=$?
    if [ "$RC" = 0 ] && grep -q 'httpd: shutdown complete' "$TMP/out"; then
        echo "PASS stress: concurrency, timeouts, metrics, graceful /shutdown"
    else
        echo "FAIL stress: exit=$RC" >&2
        cat "$TMP/out" "$TMP/err" >&2
        exit 1
    fi
else
    echo "FAIL stress: python driver failed" >&2
    cat "$TMP/err" >&2
    exit 1
fi
PID=""
