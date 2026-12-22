// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr31034.c
// tags: portable c89
// c-note: the static inline mod helper is a plain fn; the
// c-note: ternary is sequenced through a temporary.
extern "C" {
    fn dpara(a: i32) -> void;
}
fn mod(a: i32, n: i32) -> i32 {
    var r: i32 = a;
    if (a >= n) {
        r = a % n;
    }
    return r;
}
fn opticurve(m: i32) -> void {
    for (var i: i32 = 0; i < m; i += 1) {
        dpara(mod(i - 1, m));
    }
}
