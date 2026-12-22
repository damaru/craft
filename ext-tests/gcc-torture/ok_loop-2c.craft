// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/loop-2c.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the __inline__ keyword is dropped; the --i < ~0 loop test is
// c-note: sequenced (decrement, then compare against c_uint max built
// c-note: as 0 - 1) and *--p = ... is sequenced (p -= 1, then store);
// c-note: (int)a pointer-to-int casts are done on a (&a[0]) pointer
// c-note: inside unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var a: [2]i32 = [0, ..];
fn f(b: i32, o: i32) -> void {
    var p: ptr i32 = null;
    var base: ptr i32 = null;
    unsafe {
        base = (&a[0]) as ptr i32;
        p = base + (b as usize);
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
            *p = (i as i32) * 3 + o;
        }
    }
}
fn g(b: i32) -> void {
    var bp: ptr i32 = null;
    var base_addr: i32 = 0;
    unsafe {
        bp = (&a[0]) as ptr i32;
        base_addr = (bp as usize) as i32;
    }
    f(b, base_addr);
}
fn main() -> i32 {
    unsafe {
        a[0] = 0;
        a[1] = 0;
    }
    g(2);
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
