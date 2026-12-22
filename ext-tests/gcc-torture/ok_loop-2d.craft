// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/loop-2d.c
// tags: portable c89 needs-libc
// c-note: K&R f(b) is normalised to a typed fn and gains a return 0;
// c-note: the --i < ~0 test and *--p store are sequenced as in
// c-note: loop-2c; the (int)a value is computed once before the loop
// c-note: (it does not change) on a (&a[0]) pointer inside unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var a: [2]i32 = [0, ..];
fn f(b: i32) -> i32 {
    var p: ptr i32 = null;
    var base: ptr i32 = null;
    var base_addr: i32 = 0;
    unsafe {
        base = (&a[0]) as ptr i32;
        p = base + (b as usize);
        base_addr = (base as usize) as i32;
    }
    var i: c_uint = b as c_uint;
    var umax: c_uint = (0 as c_uint) - 1;
    while (true) {
        i -= 1;
        if (!(i < umax)) {
            break;
        }
        unsafe {
            p = p - 1;
            *p = (i as i32) * 3 + base_addr;
        }
    }
    return 0;
}
fn main() -> i32 {
    unsafe {
        a[0] = 0;
        a[1] = 0;
    }
    f(2);
    var v0: i32 = 0;
    var v1: i32 = 0;
    var ai: i32 = 0;
    var bp: ptr i32 = null;
    unsafe {
        v0 = a[0];
        v1 = a[1];
        bp = (&a[0]) as ptr i32;
        ai = (bp as usize) as i32;
    }
    if (v0 != ai || v1 != ai + 3) {
        abort();
    }
    exit(0);
    return 0;
}
