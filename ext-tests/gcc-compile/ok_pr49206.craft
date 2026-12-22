// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr49206.c
// tags: portable c89 gcc-ext
// c-note: dg lines are dropped; the implicitly declared foo is an
// c-note: extern "C" fn taking ptr void (foo() concretised to
// c-note: foo(null)). volatile on g_5 is dropped; the extern data
// c-note: objects are defined file-scope vars (TI-43). 0x200003 is
// c-note: folded to decimal 2097155.
struct S1 {
    f0: c_short
}
var g_5: S1 = S1 { f0: 0 };
var g_120: i32 = 0;
var i: i32 = 0;
var g_339: c_short = 0;
extern "C" {
    fn foo(p: ptr void) -> i32;
}
fn func_72(x: i32, y: i32, var z: S1) -> i32 {
    var lim: c_short = 16 as c_short;
    for (z.f0 = (0 - 3) as c_short; z.f0 > lim; z.f0 = (z.f0 + (1 as c_short)) as c_short) {
        var r: i32 = foo(null);
    }
    var gr: i32 = 0;
    unsafe {
        gr = g_120;
    }
    return gr;
}
fn main() -> i32 {
    unsafe {
        var gv: i32 = g_339 as i32;
        var mm: i32 = gv % 2097155;
        while (mm != 0) { }
    }
    var iv2: i32 = 0;
    unsafe {
        iv2 = i;
    }
    if (iv2 != 0) {
        var g5v: S1 = S1 { f0: 0 };
        unsafe {
            g5v = g_5;
        }
        var rr: i32 = func_72(0, 0, g5v);
    }
    var gp: ptr void = null;
    unsafe {
        gp = (&g_339) as ptr void;
    }
    var fr: i32 = foo(gp);
    return 0;
}
