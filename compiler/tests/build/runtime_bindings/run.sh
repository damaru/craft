#!/bin/sh
# Regression tests for the httpd runtime blockers:
#   1. scope timeout bounds the scope body task and sleep/checkpoint yield
#      Result(void, Cancelled);
#   2. generic std/sync and std/atomic compile beside a scope unit without
#      conflicting C prototypes;
#   3. the target preset's default GC binding links Dyn without an override.
set -eu

HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../../.." && pwd)
CRAFT=${CRAFT:-$ROOT/build/craft}
TMP=$(mktemp -d "${TMPDIR:-/tmp}/craft-runtime-bindings.XXXXXX")
trap 'rm -rf "$TMP"' EXIT HUP INT TERM

# --- 1. scope timeout body + sleep/checkpoint results --------------------
cat >"$TMP/scope_timeout.craft" <<'SC'
use io = include(std/io.craft);

fn slow() -> i32 {
    match sleep(1000) {
        Ok(_) => { io.println("slept"); return 200; }
        Err(_) => { io.println("cancelled"); return 504; }
    }
}

fn main() -> i32 {
    const c: Result(void, Cancelled) = checkpoint();
    match c {
        Ok(_) => { }
        Err(_) => { return 9; }
    }
    const r: i32 = scope timeout(120ms) {
        slow()
    };
    match r {
        504 => { return 0; }
        default => { return 1; }
    }
}
SC

for binding in posix c11 single; do
    mkdir -p "$TMP/t_$binding/sci" "$TMP/t_$binding/out"
    (cd "$TMP" && "$CRAFT" build --target linux-x86_64 \
        --thread-binding="$binding" --gc-binding=boehm \
        --sci-dir "$TMP/t_$binding/sci" --out-dir "$TMP/t_$binding/out" \
        -o "$TMP/t_$binding/out/scope_timeout" scope_timeout.craft)
    got=$("$TMP/t_$binding/out/scope_timeout")
    [ "$got" = "cancelled" ] || {
        echo "scope timeout ($binding): expected 'cancelled', got '$got'" >&2
        exit 1
    }
done

# --- 2. std/sync + std/atomic + scope in one unit -----------------------
cat >"$TMP/sync_scope.craft" <<'SC'
use sync = include(std/sync.craft);
use atomic = include(std/atomic.craft);

fn work() -> i32 { return 1; }

fn main() -> i32 {
    const ch = sync.Channel(u32).new(1);
    const a: atomic.Atomic(u32) = atomic.Atomic(u32).new(0);
    const r: Result(i32, Cancelled) = scope {
        const t = start work();
        t.join()
    };
    match r {
        Ok(v) => { if v != 1 { return 3; } }
        Err(_) => { return 2; }
    }
    match ch.send(7) {
        Ok(_) => { }
        Err(_) => { return 4; }
    }
    match ch.recv() {
        Ok(v) => { if v != 7 { return 5; } }
        Err(_) => { return 6; }
    }
    ch.close();
    a.store(11, atomic.Ordering.SeqCst);
    if a.load(atomic.Ordering.SeqCst) != 11 { return 7; }
    if a.fetch_add(1, atomic.Ordering.SeqCst) != 11 { return 8; }
    if a.load(atomic.Ordering.SeqCst) != 12 { return 9; }
    return 0;
}
SC

mkdir -p "$TMP/sync/sci" "$TMP/sync/out"
(cd "$TMP" && "$CRAFT" build --target linux-x86_64 \
    --thread-binding=posix --gc-binding=boehm \
    --sci-dir "$TMP/sync/sci" --out-dir "$TMP/sync/out" \
    -o "$TMP/sync/out/sync_scope" sync_scope.craft)
"$TMP/sync/out/sync_scope" || {
    echo "sync+scope: program exited $?" >&2
    exit 1
}

# --- 3. target preset default GC binding links Dyn ----------------------
cat >"$TMP/dyn_default.craft" <<'SC'
use d = include(std/dyn.craft);

fn main() -> i32 {
    const v: d.Dyn = d.Dyn.from_i64(41);
    if v.as_i64() != 41 { return 1; }
    var m: d.Dyn = d.Dyn.map();
    m.set(d.Dyn.str_copy("k"), d.Dyn.from_i64(1));
    if m.get(d.Dyn.str_copy("k")).as_i64() != 1 { return 2; }
    return 0;
}
SC

mkdir -p "$TMP/dyn/sci" "$TMP/dyn/out"
(cd "$TMP" && "$CRAFT" build --target linux-x86_64 \
    --sci-dir "$TMP/dyn/sci" --out-dir "$TMP/dyn/out" \
    -o "$TMP/dyn/out/dyn_default" dyn_default.craft)
"$TMP/dyn/out/dyn_default" || {
    echo "dyn default GC: program exited $?" >&2
    exit 1
}

exit 0
