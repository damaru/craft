// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030606-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_memset becomes cinclude memset; pointer post-increment
// c-note: stores are sequenced as store then x += 1; *x++ = ... and
// c-note: pointer difference are handled inside unsafe; the difference is
// c-note: computed as a usize byte difference divided by sizeof(i32);
// c-note: mutable pointer parameter x is declared var.
use string = cinclude("string.h");
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
fn foo(var x: ptr i32, b: i32) -> ptr i32 {
    unsafe {
        *x = 55;
        x = x + 1;
        if (b != 0) {
            *x = b;
            x = x + 1;
        }
    }
    return x;
}
fn main() -> i32 {
    var a: [5]i32 = [0, ..];
    var base: ptr i32 = (&a[0]) as ptr i32;
    var r: ptr i32 = null;
    var d: usize = 0;
    unsafe {
        string.memset((&a[0]) as ptr void, 1, sizeof([5]i32));
        r = foo(base, 0);
        d = ((r as usize) - (base as usize)) / sizeof(i32);
    }
    if (((d != 1) || (a[0] != 55)) || (a[1] != a[4])) {
        abort();
    }
    unsafe {
        string.memset((&a[0]) as ptr void, 1, sizeof([5]i32));
        r = foo(base, 2);
        d = ((r as usize) - (base as usize)) / sizeof(i32);
    }
    if (((d != 2) || (a[0] != 55)) || (a[1] != 2)) {
        abort();
    }
    exit(0);
    return 0;
}
