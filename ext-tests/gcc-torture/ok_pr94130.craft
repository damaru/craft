// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr94130.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_memset becomes the cinclude string.h memset and
// c-note: sizeof(a) becomes sizeof([8]i32); the empty asm volatile
// c-note: barrier in the else branch is dropped.
use cs = cinclude("string.h");
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var a: [8]i32 = [0, ..];
    var b: ptr c_char = null;
    unsafe {
        b = cs.memset((&a[0]) as ptr void, 0, sizeof([8]i32)) as ptr c_char;
    }
    a[0] = 1;
    a[1] = 2;
    a[2] = 3;
    unsafe {
        if (b != ((&a[0]) as ptr c_char)) {
            abort();
        }
    }
    return 0;
}
