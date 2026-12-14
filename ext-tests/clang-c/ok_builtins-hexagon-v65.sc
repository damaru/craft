// source: refs/rust/src/llvm-project/clang/test/Sema/builtins-hexagon-v65.c
// tags: sema hexagon target
// review: fixed main added (the file had no main and never linked)
// c-note: expected-no-diagnostics upstream (the target-specific builtins of
// Hexagon v65 must be declared for the right CPU). SafeC has no builtins and
// no target attributes, so each Hexagon builtin is a local fn with the same
// signature: S6_rol_i_r rotates left by the immediate, vsplatrbp broadcasts a
// byte, and A6_vcmpbeq_notany returns whether no byte lanes are equal. The
// bodies approximate the semantics; the point kept is the signatures.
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
    var r: c_uint = 0;
    r += builtin_needs_v60(1);
    r += builtin_needs_v62(1) as c_uint;
    r += builtin_needs_v65(1, 1);
    if (r == 0) { return 1; }
    return 0;
}
