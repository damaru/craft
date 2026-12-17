// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr97576.c
// tags: portable c89 gcc-ext needs-cpp
// c-note: the dg gnu17/non_strict_prototype/avx512dq lines
// c-note: and __attribute__((simd)) are dropped (no SafeC
// c-note: equivalent). The permissive calls gf(pc) and
// c-note: gf(gf), passing function values to a (void)
// c-note: function, are approximated by giving gf/ty a
// c-note: ptr void parameter and passing the function
// c-note: addresses formed inside unsafe.
extern "C" {
    fn pc() -> void;
}
fn gf(p: ptr void) -> void {
    var np: ptr void = null;
    ty(np);
}
fn ty(p: ptr void) -> void {
    var a1: ptr void = null;
    var a2: ptr void = null;
    unsafe {
        a1 = (&pc) as ptr void;
        a2 = (&gf) as ptr void;
    }
    gf(a1);
    gf(a2);
}
