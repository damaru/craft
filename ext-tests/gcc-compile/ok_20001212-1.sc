// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20001212-1.c
// tags: portable c89
// c-note: long double maps to f64 (no wider float type in SafeC); the C
// c-note: body falls off the end, so the accumulated b is returned.
struct ld {
    l: f64,
}
fn a(x: ld, y: ld) -> ld {
    var b: ld = ld { l: 0.0 };
    b.l = x.l + y.l;
    return b;
}