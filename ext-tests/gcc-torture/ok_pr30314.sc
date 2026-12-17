// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr30314.c
// tags: portable c99 needs-libc gcc-ext
// c-note: the included ../../gcc.dg/tree-ssa/pr30314.c is inlined
// c-note: here. __builtin_mul_overflow_p(x, K, 0T) is rewritten as
// c-note: the widened comparison x > MAX(T)/K in u64, which is the
// c-note: same predicate for the c_uint (32-bit) and c_ulong (64-bit,
// c-note: LP64) cases. The noipa attributes are dropped and
// c-note: __builtin_abort becomes abort. ~0U/~0UL are 0 - 1 in the
// c-note: target unsigned type.
extern "C" {
    fn abort() -> void;
}
fn foo(x: c_uint) -> i32 {
    var mx: u64 = ((0 as u32) - (1 as u32)) as u64;
    if ((x as u64) > (mx / (35 as u64))) {
        return 1;
    }
    return 0;
}
fn bar(x: c_ulong) -> i32 {
    var mx: u64 = (0 as u64) - (1 as u64);
    if ((x as u64) > (mx / (35 as u64))) {
        return 1;
    }
    return 0;
}
fn baz(x: c_uint) -> i32 {
    var mx: u64 = ((0 as u32) - (1 as u32)) as u64;
    if ((x as u64) > (mx / (42 as u64))) {
        return 1;
    }
    return 0;
}
fn qux(x: c_ulong) -> i32 {
    var mx: u64 = (0 as u64) - (1 as u64);
    if ((x as u64) > (mx / (42 as u64))) {
        return 1;
    }
    return 0;
}
fn main() -> i32 {
    var mumax: c_uint = ((0 as u32) - (1 as u32)) as c_uint;
    var mulmax: c_ulong = (0 as c_ulong) - (1 as c_ulong);
    var t35u: c_uint = mumax / (35 as c_uint);
    var t35l: c_ulong = mulmax / (35 as c_ulong);
    var t42u: c_uint = mumax / (42 as c_uint);
    var t42l: c_ulong = mulmax / (42 as c_ulong);
    if (foo(0) != 0 || foo(t35u) != 0 || foo(t35u + (1 as c_uint)) != 1 || foo(mumax) != 1) {
        abort();
    }
    if (bar(0) != 0 || bar(t35l) != 0 || bar(t35l + (1 as c_ulong)) != 1 || bar(mulmax) != 1) {
        abort();
    }
    if (baz(0) != 0 || baz(t42u) != 0 || baz(t42u + (1 as c_uint)) != 1 || baz(mumax) != 1) {
        abort();
    }
    if (qux(0) != 0 || qux(t42l) != 0 || qux(t42l + (1 as c_ulong)) != 1 || qux(mulmax) != 1) {
        abort();
    }
    return 0;
}
