// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr111422.c
// tags: portable c89 needs-libc
// c-note: the file-scope int *c = &b is built in main inside unsafe (no
// c-note: unsafe context at item level) and set to null at item level; the
// c-note: 2^64-8 constant is (0 - 8) in c_ulonglong; the ptr parameter is
// c-note: copied to a local for indexed writes in unsafe; var global
// c-note: accesses are sequenced in unsafe blocks.
extern "C" {
    fn abort() -> void;
}
var ga: i32 = 0;
var gb: i32 = 0;
var gcp: ptr i32 = null;
var gd: c_uint = 0;
var ge: c_schar = 0;
var gf: i32 = 1;
fn foo(k: i32, l: ptr c_schar) -> i32 {
    var lp: ptr c_schar = l;
    if (k < 6) {
        var av: i32 = 0;
        unsafe {
            av = ga;
        }
        return av;
    }
    unsafe {
        lp[0] = 8 as c_schar;
        lp[1] = 8 as c_schar;
        lp[k - 1] = 8 as c_schar;
    }
    return 0;
}
fn bar(k: i32) -> i32 {
    var garr: [11]c_schar = [0, ..];
    var hv: i32 = foo(k, (&garr[0]) as ptr c_schar);
    return hv;
}
fn main() -> i32 {
    unsafe {
        gcp = (&gb) as ptr i32;
        while (gb < 8) {
            gb += 1;
        }
    }
    var n: [8]ptr i32 = [null, ..];
    var big: c_ulonglong = (0 as c_ulonglong) - (8 as c_ulonglong);
    var j: i32 = 0;
    var cont: bool = true;
    while (cont) {
        var cv: i32 = 0;
        unsafe {
            var cp: ptr i32 = gcp;
            cv = *cp;
        }
        var bv: i32 = bar(cv);
        var cv2: i32 = 0;
        unsafe {
            var cp2: ptr i32 = gcp;
            cv2 = *cp2;
        }
        var sum: c_ulonglong = big + (bv as c_ulonglong) + (cv2 as c_ulonglong) + (j as c_ulonglong);
        if (sum < (2 as c_ulonglong)) {
            unsafe {
                n[j] = (&gf) as ptr i32;
            }
            j += 1;
        } else {
            cont = false;
        }
    }
    var ev: c_schar = 0;
    unsafe {
        ev = ge;
    }
    while (ev <= (4 as c_schar)) {
        unsafe {
            var np: ptr i32 = n[0];
            var rv: i32 = *np;
            if (rv == gf) {
                gd = 1 as c_uint;
            } else {
                gd = 0 as c_uint;
            }
        }
        ev = ((ev as i32) + 1) as c_schar;
        unsafe {
            ge = ev;
        }
    }
    var dv2: c_uint = 0;
    unsafe {
        dv2 = gd;
    }
    if (dv2 != (1 as c_uint)) {
        abort();
    }
    return 0;
}
