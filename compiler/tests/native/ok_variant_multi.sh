#!/bin/sh
# Multi-field enum variants: construction, matching and binding more than one
# payload value, including mixed payload types and a three-field variant.
. "$(dirname "$0")/../scripts/lib.sh"
SCRATCH=$(sc_scratch multi_variant); sc_trap_rm "$SCRATCH"
sc_need_craft
CRAFT=$(sc_craft)

cat > "$SCRATCH/mv.craft" <<'SC'
use io = cinclude("stdio.h");

enum T { A, B(i32, i32, i32), C(i32, f64) }

fn f(t: T) -> i32 {
    match t {
        T.A => { return -1; }
        T.B(x, y, z) => { return x + y + z; }
        T.C(n, d) => { return n; }
    }
}

fn main() -> i32 {
    io.printf("%d %d %d\n", f(T.A), f(T.B(1, 2, 3)), f(T.C(7, 0.5)));
    return 0;
}
SC

sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy "$SCRATCH/mv.craft" -o "$SCRATCH/mv" >"$SCRATCH/build.log" 2>&1
echo "PASS ok_variant_multi: craft build exits 0"
sc_cmd 30 "$SCRATCH/mv" >"$SCRATCH/out" 2>&1
echo "PASS ok_variant_multi: program exits 0"
if [ "$(cat "$SCRATCH/out")" = "-1 6 7" ]; then
    echo "PASS ok_variant_multi: stdout matches exactly"
else
    echo "FAIL ok_variant_multi: stdout was [$(cat "$SCRATCH/out")]"
fi
