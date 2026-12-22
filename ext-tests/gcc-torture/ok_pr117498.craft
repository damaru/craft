// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr117498.c
// tags: portable c89
// c-note: the volatile global c is never written and becomes a const;
// c-note: the var global d loop is mirrored in a local with write-back in
// c-note: unsafe; the ptr parameters are copied to locals for indexed
// c-note: accesses in unsafe; &g is taken inside unsafe in baz.
const gvc: i32 = 1;
var ga: i32 = 0;
var gd: i32 = 0;
var gf: i32 = 0;
var gg: c_char = 0;
fn foo() -> i32 {
    if (gvc == 0) {
        return 0 - 1;
    }
    return 1;
}
fn bar(h: i32, i: i32, k: ptr c_char, m: ptr c_char) -> void {
    var kp: ptr c_char = k;
    var mp: ptr c_char = m;
    var cont: bool = true;
    while (cont) {
        var dv: i32 = 0;
        unsafe {
            dv = gd;
        }
        if (dv < i) {
            for (var j: i32 = 0; j < h; j += 1) {
                var cv: c_char = 0;
                unsafe {
                    cv = kp[4 * j];
                    mp[j] = cv;
                }
            }
            unsafe {
                gd = dv + 2;
            }
        } else {
            cont = false;
        }
    }
}
fn baz(h: c_long) -> void {
    var n: c_char = 0;
    var np: ptr c_char = null;
    var gp: ptr c_char = null;
    unsafe {
        np = (&n) as ptr c_char;
        gp = (&gg) as ptr c_char;
    }
    bar(h as i32, 4, np, gp);
}
fn main() -> i32 {
    unsafe {
        gf = foo();
    }
    var fv: i32 = 0;
    unsafe {
        fv = gf;
    }
    var uc: c_uchar = fv as c_uchar;
    baz(((uc as i32) - 4) as c_long);
    return 0;
}
