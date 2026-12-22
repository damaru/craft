// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr21293.c
// tags: portable c89
// c-note: the anonymous struct gets the name g_t. The unary plus in
// c-note: + -1 is dropped (TI-47). &g.x[-1] is formed by pointer
// c-note: arithmetic on (&g.x[0]) inside unsafe because g is a var
// c-note: global.
struct g_t {
    x: [1]f64
}
var g: g_t = g_t { x: [0.0] };
extern "C" {
    fn k(a: ptr f64, b: ptr f64) -> void;
}
fn h(Tmp8: i32) -> void {
    for (var i: i32 = 1; i <= Tmp8; i += 1) {
        var pa: ptr f64 = null;
        var pb: ptr f64 = null;
        unsafe {
            var base: ptr f64 = (&g.x[0]) as ptr f64;
            pa = base - (1 as usize);
            pb = (&g.x[Tmp8 - 1]) as ptr f64;
        }
        k(pa, pb);
    }
}
