// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/blk.c
// tags: portable c89 needs-libc
// c-note: the anonymous struct becomes a named struct blk_s. Global
// c-note: reads/writes and address formation are inside unsafe
// c-note: (E401). foobar is implicit int, so it returns i32 with a
// c-note: return 0 added (its value is discarded by the caller);
// c-note: the undeclared xxx call is declared extern "C" taking
// c-note: the two struct pointers. printf comes from cinclude
// c-note: stdio.h. main falls off the end; return 0 added.
use io = cinclude("stdio.h");
struct blk_s {
    a: f64,
    b: f64,
    c: f64,
    d: f64,
    e: f64,
    f: f64,
    g: f64,
    h: f64,
    i: f64,
    j: f64,
    k: f64,
    l: f64,
    m: f64,
    n: f64,
    o: f64,
    p: f64,
    q: f64,
    r: f64,
    s: f64,
    t: f64
}
var foo: blk_s = blk_s { a: 0.0, b: 0.0, c: 0.0, d: 0.0, e: 0.0, f: 0.0, g: 0.0, h: 0.0, i: 0.0, j: 0.0, k: 0.0, l: 0.0, m: 0.0, n: 0.0, o: 0.0, p: 0.0, q: 0.0, r: 0.0, s: 0.0, t: 0.0 };
var bar: blk_s = blk_s { a: 0.0, b: 0.0, c: 0.0, d: 0.0, e: 0.0, f: 0.0, g: 0.0, h: 0.0, i: 0.0, j: 0.0, k: 0.0, l: 0.0, m: 0.0, n: 0.0, o: 0.0, p: 0.0, q: 0.0, r: 0.0, s: 0.0, t: 0.0 };
extern "C" {
    fn xxx(a: ptr blk_s, b: ptr blk_s) -> c_int;
}
fn foobar() -> i32 {
    var fp: ptr blk_s = null;
    var bp: ptr blk_s = null;
    unsafe {
        foo = bar;
        fp = (&foo) as ptr blk_s;
        bp = (&bar) as ptr blk_s;
    }
    xxx(fp, bp);
    return 0;
}
fn main() -> i32 {
    var fg: f64 = 0.0;
    unsafe {
        bar.g = 1.0;
        foo.g = 2.0;
    }
    foobar();
    unsafe {
        fg = foo.g;
    }
    io.printf("%lf\n", fg);
    return 0;
}
