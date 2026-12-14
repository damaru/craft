// source: refs/rust/src/llvm-project/clang/test/Sema/builtins-hvx-v60.c
// tags: sema hexagon
// review: ok
// c-note: upstream is -verify with three mutually exclusive RUNs (-DTEST_HVXV60/62/65)
// on hexagonv60 with +hvxv60: the v60 block is expected-no-diagnostics, the v62
// and v65 blocks are expected-errors (needs target feature hvxv62/hvxv65). An
// ok_ test must check clean, so the three guarded blocks are merged
// unconditionally, the expected errors are dropped, and each builtin becomes a
// stub fn returning i32. SafeC has no vector types and array return types do
// not lower, so Vect1024/Vect2048/HVX_Vector/HVX_VectorPair (128/256-byte long
// vectors) flatten to i32 descriptors. main is added for run mode (the C test
// has none).
fn __builtin_HEXAGON_V6_hi_128B(a: i32) -> i32 { return a; }

fn __builtin_HEXAGON_V6_lvsplatb_128B(a: c_char) -> i32 { return a as i32; }

fn __builtin_HEXAGON_V6_vdd0_128B() -> i32 { return 0; }

fn builtin_needs_v60(a: i32) -> i32 {
    return __builtin_HEXAGON_V6_hi_128B(a);
}

fn builtin_needs_v62(a: c_char) -> i32 {
    return __builtin_HEXAGON_V6_lvsplatb_128B(a);
}

fn builtin_needs_v65() -> i32 {
    return __builtin_HEXAGON_V6_vdd0_128B();
}

fn main() -> i32 {
    var a: i32 = 0;
    var b: c_char = 0;
    var x: i32 = builtin_needs_v60(a);
    var y: i32 = builtin_needs_v62(b);
    var z: i32 = builtin_needs_v65();
    if (x == 9999) { return 1; }
    if (y == 9999) { return 1; }
    if (z == 9999) { return 1; }
    return 0;
}
