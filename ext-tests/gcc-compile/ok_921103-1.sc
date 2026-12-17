// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/921103-1.c
// tags: portable c89
// c-note: the anonymous struct is named s_s. The chained assignment
// c-note: x = y = 0 is sequenced; reading the global s and taking
// c-note: &s.f2 are inside unsafe. g is given an extern C
// c-note: declaration; f (implicit int) returns 0 on fall-off.
struct s_s {
    f1: c_uint,
    f2: c_uint
}
var s: s_s = s_s { f1: 0, f2: 0 };
extern "C" {
    fn g(p: ptr c_uint, v: c_uint, n: i32) -> i32;
}
fn f() -> i32 {
    var x: c_uint = 0;
    var y: c_uint = 0;
    x = 0;
    y = 0;
    while ((y % (4 as c_uint)) != (0 as c_uint)) {
        y += 1;
    }
    var pf: ptr c_uint = null;
    var fv: c_uint = 0;
    unsafe {
        pf = (&s.f2) as ptr c_uint;
        fv = s.f1;
    }
    g(pf, fv + x, 4);
    return 0;
}
