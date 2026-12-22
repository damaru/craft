// source: refs/rust/src/llvm-project/clang/test/Sema/builtins-hexagon-v60.c
// tags: sema hexagon target
// review: ok
// c-note: upstream is -verify under three RUNs (-DTEST_V60/-DTEST_V62/
// -DTEST_V65 on hexagonv60): only the v60 call is expected-no-diagnostics;
// the v62 and v65 calls are expected-errors (target feature missing). An
// ok_ test must check clean, so the two error calls are normalised to the
// well-formed form (the shape each function keeps on a CPU that has the
// feature, as in the v65 translation), keeping the function names,
// signatures and builtin spellings: __builtin_HEXAGON_S6_rol_i_r rotates
// left, S6_vsplatrbp broadcasts a byte, A6_vcmpbeq_notany returns whether
// no byte lanes are equal. The three #ifdef branches are all kept (three
// separate RUNs define one each); the expected-error annotations are
// dropped. main is added and calls all three with dummy values (the C
// test has none).
fn __builtin_HEXAGON_S6_rol_i_r(Rs: c_uint, n: c_uint) -> c_uint {
    return ((Rs << n) | (Rs >> (32 - n)));
}

fn __builtin_HEXAGON_S6_vsplatrbp(Rs: c_uint) -> c_ulonglong {
    return (Rs & 0xff) as c_ulonglong * 0x0101010101010101;
}

fn __builtin_HEXAGON_A6_vcmpbeq_notany(Rss: c_ulonglong, Rtt: c_ulonglong) -> c_uint {
    if (Rss == Rtt) { return 0; }
    return 1;
}

fn builtin_needs_v60(Rs: c_uint) -> c_uint {
    return __builtin_HEXAGON_S6_rol_i_r(Rs, 3);
}

fn builtin_needs_v62(Rs: c_uint) -> c_ulonglong {
    return __builtin_HEXAGON_S6_vsplatrbp(Rs);
}

fn builtin_needs_v65(Rss: c_ulonglong, Rtt: c_ulonglong) -> c_uint {
    return __builtin_HEXAGON_A6_vcmpbeq_notany(Rss, Rtt);
}

fn main() -> i32 {
    var a: c_uint = builtin_needs_v60(1);
    var b: c_ulonglong = builtin_needs_v62(1);
    var c: c_uint = builtin_needs_v65(1, 2);
    if (a == 8) { return 0; }
    return 1;
}
