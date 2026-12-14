// source: refs/rust/src/llvm-project/clang/test/Sema/builtins-hvx-v65.c
// tags: sema hexagon target
// review: fixed main added (the file had no main); the array-return build gap is ISS-179 and is noted, not xfailed (check mode)
// c-note: expected-no-diagnostics upstream (Hexagon HVX builtins for v65).
// SafeC has no vector types, so Vect1024/Vect2048 (long vectors of 128/256
// bytes) become arrays of c_long of the matching length (16 and 32 elements on
// a 64-bit c_long), HVX_Vector/HVX_VectorPair are aliases of them, and each
// builtin is a local fn with the same signature: hi returns the low half,
// lvsplatb broadcasts the char, vdd0 returns a zero pair.
type Vect1024 = [16]c_long;
type Vect2048 = [32]c_long;
type HVX_Vector = Vect1024;
type HVX_VectorPair = Vect2048;

fn __builtin_HEXAGON_V6_hi_128B(a: HVX_VectorPair) -> HVX_Vector {
    return [a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7],
            a[8], a[9], a[10], a[11], a[12], a[13], a[14], a[15]];
}

fn __builtin_HEXAGON_V6_lvsplatb_128B(a: c_char) -> HVX_Vector {
    var v: HVX_Vector = [0, ..];
    var b: c_long = a as c_long;
    for (var i: i32 = 0; i < 16; i += 1) {
        v[i] = b;
    }
    return v;
}

fn __builtin_HEXAGON_V6_vdd0_128B() -> HVX_VectorPair {
    return [0, ..];
}

fn builtin_needs_v60(a: HVX_VectorPair) -> HVX_Vector {
    return __builtin_HEXAGON_V6_hi_128B(a);
}

fn builtin_needs_v62(a: c_char) -> HVX_Vector {
    return __builtin_HEXAGON_V6_lvsplatb_128B(a);
}

fn builtin_needs_v65() -> HVX_VectorPair {
    return __builtin_HEXAGON_V6_vdd0_128B();
}

fn main() -> i32 {
    var pair: HVX_VectorPair = [0, ..];
    var lo: HVX_Vector = builtin_needs_v60(pair);
    var sp: HVX_Vector = builtin_needs_v62(1);
    var zero: HVX_VectorPair = builtin_needs_v65();
    if (lo[0] != 0) { return 1; }
    if (sp[0] != 1) { return 1; }
    if (zero[0] != 0) { return 1; }
    return 0;
}
