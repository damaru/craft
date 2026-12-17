// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/loop-3c.c
// tags: portable c89 needs-libc needs-cpp
// c-note: <limits.h> is resolved by hand (INT_MAX is 2147483647);
// c-note: K&R f is normalised to a typed fn returning 0; sh >>= 1 is
// c-note: sequenced (shift, then use); the do/while is a while(true)
// c-note: loop with a trailing test; the ((unsigned)i << 3) + (char*)a
// c-note: value is built from a usize address of &a[0] inside unsafe
// c-note: and stored as ptr void; the global void * array is
// c-note: written/read inside unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
const int_max: i32 = 2147483647;
var a: [255]ptr void = [null, ..];
fn f(m: i32) -> i32 {
    var i: i32 = m;
    var sh: i32 = 0x100;
    while (true) {
        sh = sh >> 1;
        var bp: ptr void = null;
        var addr: usize = 0 as usize;
        var delta: c_uint = (i as c_uint) << 3;
        unsafe {
            bp = (&a[0]) as ptr void;
            addr = (bp as usize) + (delta as usize);
            a[sh] = addr as ptr void;
        }
        i += 4;
        if (!(i < int_max / 2 + 1 + 4 * 4)) {
            break;
        }
    }
    return 0;
}
fn main() -> i32 {
    var av0: ptr void = null;
    var av1: ptr void = null;
    unsafe {
        a[0x10] = null;
        a[0x08] = null;
    }
    f(int_max / 2 + int_max / 4 + 2);
    unsafe {
        av0 = a[0x10];
        av1 = a[0x08];
    }
    if (av0 != null || av1 != null) {
        abort();
    }
    unsafe {
        a[0x10] = null;
        a[0x08] = null;
    }
    f(int_max / 2 + 1);
    unsafe {
        av0 = a[0x10];
        av1 = a[0x08];
    }
    if (av0 == null || av1 != null) {
        abort();
    }
    exit(0);
    return 0;
}
