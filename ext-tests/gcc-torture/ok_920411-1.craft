// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920411-1.c
// tags: portable c89 needs-libc
// c-note: K&R f(w) normalized to a typed ptr c_char parameter; p =
// c-note: (char*)&x is a pointer cast in unsafe and p[k] is pointer
// c-note: indexing in unsafe; sizeof(long) is folded to 8 (c_long on
// c-note: LP64); --i in the for condition is sequenced into the loop
// c-note: head; ~0UL/(unsigned char)~0 * ' ' is computed in c_ulong;
// c-note: implicitly declared main/abort/exit become typed/extern.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(w: ptr c_char) -> c_long {
    var k: c_long = 0;
    var i2: c_long = 0;
    var c1: c_long = 0;
    var x: c_long = 0;
    var p: ptr c_char = null;
    unsafe {
        p = (&x) as ptr c_char;
    }
    for (i2 = 0; i2 < 1; i2 += 1) {
        for (k = 0; k < (8 as c_long); k += 1) {
            unsafe {
                p[k as usize] = w[k as usize];
            }
        }
        c1 = c1 + x;
    }
    return c1;
}
fn main() -> i32 {
    var a: [8]c_char = [0, ..];
    var i3: c_long = 8;
    while (true) {
        i3 -= 1;
        if (i3 < 0) {
            break;
        }
        a[i3 as usize] = ' ' as c_char;
    }
    var expv: c_ulong = (((0 as c_ulong) - (1 as c_ulong)) / (255 as c_ulong)) * (32 as c_ulong);
    if ((f((&a[0]) as ptr c_char) as c_ulong) != expv) {
        abort();
    }
    exit(0);
    return 0;
}
