// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr43236.c
// tags: portable c89 needs-libc gcc-ext
// c-note: memset/memcmp come from cinclude string.h plus an extern "C"
// c-note: memcmp declaration (c99.sc has no memcmp); the C+10 memset
// c-note: target is &c[10]; for (i = 20; i-- > 10;) is sequenced as
// c-note: save the old i, decrement, then test the saved value.
use cs = cinclude("string.h");
extern "C" {
    fn abort() -> void;
    fn memcmp(s1: ptr const void, s2: ptr const void, n: usize) -> c_int;
}
fn main() -> i32 {
    var a: [30]c_char = [0, ..];
    var b: [30]c_char = [0, ..];
    var c: [30]c_char = [0, ..];
    var i: i32 = 20;
    unsafe {
        cs.memset((&a[0]) as ptr void, 1 as c_int, 30 as usize);
        cs.memset((&b[0]) as ptr void, 1 as c_int, 30 as usize);
    }
    while (true) {
        var old: i32 = i;
        i -= 1;
        if (!(old > 10)) {
            break;
        }
        a[i] = 0;
        b[i] = 0;
    }
    unsafe {
        cs.memset((&c[0]) as ptr void, 1 as c_int, 30 as usize);
        cs.memset((&c[10]) as ptr void, 0 as c_int, 10 as usize);
        if (memcmp((&a[0]) as ptr const void, (&c[0]) as ptr const void, 30 as usize) != 0 || memcmp((&b[0]) as ptr const void, (&c[0]) as ptr const void, 30 as usize) != 0) {
            abort();
        }
    }
    return 0;
}
