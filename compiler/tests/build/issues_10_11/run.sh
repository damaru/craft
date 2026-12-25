#!/bin/sh
# Regression checks for tensor issues 10 and 11: struct/Result-returning
# functions are prototyped before use, and an io.println in an error arm does
# not corrupt later C declarations/returns.
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../../.." && pwd)
CRAFT=${CRAFT:-$ROOT/build/craft}
TIMEOUT=${TIMEOUT:-60}
TMP=$(mktemp -d "${TMPDIR:-/tmp}/craft-issues1011.XXXXXX")
trap 'rm -rf "$TMP"' EXIT HUP INT TERM
run() {
    if command -v timeout >/dev/null 2>&1; then timeout "$TIMEOUT" "$@"; else "$@"; fi
}
cat >"$TMP/lib.craft" <<'SC'
use io = include(std/io.craft);
use vec = include(std/vec.craft);

pub struct Desc { pub n: usize }

pub fn parse_desc(raw: []u8) -> Result(Desc, i32) {
    if raw.len == 0 { return Err(1); }
    return Ok(Desc { n: raw.len as usize });
}

pub fn parse_desc_file(raw: []u8) -> Result(Desc, i32) {
    return parse_desc(raw);
}

fn pmv_trap(x: i32) -> vec.Vec(f32) {
    return match x {
        0 => { vec.Vec(f32).new() }
        _ => { io.println("pmv failed"); trap("pmv failed"); vec.Vec(f32).new() }
    };
}

pub fn use_later() -> Result(f32, i32) {
    const vals: vec.Vec(f32) = pmv_trap(0);
    const logits: vec.Vec(f32) = pmv_trap(0);
    const gate: f32 = if vals.len() > 0 { 1.0 } else { 0.0 };
    const _ = logits;
    return Ok(gate);
}
SC
cat >"$TMP/main.craft" <<'SC'
use lib = include(./lib.craft);
fn main() -> i32 {
    const b: [3]u8 = [97, 98, 99];
    match lib.parse_desc_file(b[..]) {
        Ok(d) => { if d.n != 3 { return 1; } }
        Err(_) => { return 2; }
    }
    match lib.use_later() {
        Ok(_) => { return 0; }
        Err(_) => { return 3; }
    }
}
SC
(cd "$TMP" && run "$CRAFT" build --target linux-x86_64 --build-dir "$TMP/out" main.craft -o "$TMP/prog" >"$TMP/build.log" 2>&1)
run "$TMP/prog"
exit 0
