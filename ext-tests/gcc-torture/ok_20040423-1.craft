// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20040423-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the local VLA struct typedef is concretised to a file-scope
// c-note: struct of [22]i32 (only call passes i=20); sizeof uses the
// c-note: type form; __builtin_memcpy becomes string.h memcpy in the
// c-note: untaken branch (unsafe).
use cs = cinclude("string.h");
extern "C" {
    fn abort() -> void;
}
struct c23 { arr: [22]i32 }
fn sub1(i: i32, j: i32) -> i32 {
    var x: [10]i32 = [0, ..];
    var y: [10]i32 = [0, ..];
    if (j == 2) {
        unsafe {
            cs.memcpy((&x[0]) as ptr void, (&y[0]) as ptr const void, 40 as usize);
        }
        return sizeof(c23) as i32;
    } else {
        return (sizeof(c23) as i32) * 3;
    }
}
fn main() -> i32 {
    if (sub1(20, 3) != (sizeof(c23) as i32) * 3) {
        abort();
    }
    return 0;
}
