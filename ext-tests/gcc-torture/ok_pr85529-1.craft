// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr85529-1.c
// tags: portable c89 needs-libc
// c-note: volatile on struct S global s is dropped; goto L becomes
// c-note: skipping the k assignment when d is zero. The loop body
// c-note: expression is sequenced preserving short-circuit: the
// c-note: guarded assignment c = k = g runs only when k < foo(k, 2);
// c-note: the discarded volatile read s.a is kept as an empty test.
// c-note: All global accesses are inside unsafe.
extern "C" {
    fn abort() -> void;
}
struct S { a: i32 }
var gb: i32 = 0;
var gc: i32 = 1;
var gd: i32 = 0;
var ge: i32 = 0;
var gf: i32 = 0;
var gg: i32 = 0;
var gs: S = S { a: 0 };
fn foo(i: c_schar, j: i32) -> c_schar {
    return if (i < (0 as c_schar)) { i } else { ((i as i32) << j) as c_schar };
}
fn main() -> i32 {
    var k: c_schar = (0 - 83) as c_schar;
    var dv: i32 = 0;
    unsafe {
        dv = gd;
    }
    if (dv != 0) {
        var ev: i32 = 0;
        var fv: i32 = 0;
        unsafe {
            ev = ge;
            fv = gf;
        }
        k = if (ev != 0 || fv != 0) { 1 as c_schar } else { 0 as c_schar };
    }
    unsafe {
        while (gb < 1) {
            var rv: i32 = 0;
            if (k < foo(k, 2)) {
                var gv: i32 = gg;
                k = gv as c_schar;
                gc = gv;
                if (gv != 0) {
                    rv = 1;
                }
            }
            if (gs.a != rv) {
            }
            gb += 1;
        }
    }
    var cv: i32 = 0;
    unsafe {
        cv = gc;
    }
    if (cv != 1) {
        abort();
    }
    return 0;
}
