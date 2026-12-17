// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20040411-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the VLA typedef int c[i+2] is concretised to [22]i32 (the only
// c-note: call passes i=20); sizeof uses the type form, which type-
// c-note: checks; 66 * sizeof(int) is resolved to 264; __builtin_memcpy
// c-note: in the untaken branch becomes string.h memcpy on the arrays.
use cs = cinclude("string.h");
extern "C" {
    fn abort() -> void;
}
fn sub1(i: i32, j: i32) -> i32 {
    var x: [10]i32 = [0, ..];
    var y: [10]i32 = [0, ..];
    if (j == 2) {
        unsafe {
            cs.memcpy((&x[0]) as ptr void, (&y[0]) as ptr const void, 40 as usize);
        }
        return sizeof([22]i32) as i32;
    } else {
        return (sizeof([22]i32) as i32) * 3;
    }
}
fn main() -> i32 {
    if (sub1(20, 3) != 264) {
        abort();
    }
    return 0;
}
