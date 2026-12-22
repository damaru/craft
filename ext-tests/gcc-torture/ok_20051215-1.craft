// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20051215-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline)) is dropped; the null test on z and the
// c-note: dereference read are explicit.
extern "C" {
    fn abort() -> void;
}
fn foo(x: i32, y: i32, z: ptr i32) -> i32 {
    var a: i32 = 0;
    var b: i32 = 0;
    for (var d: i32 = 0; d < y; d += 1) {
        unsafe {
            if (z != null) {
                b = d * (*z);
            }
        }
        for (var c: i32 = 0; c < x; c += 1) {
            a += b;
        }
    }
    return a;
}
fn main() -> i32 {
    if (foo(3, 2, null) != 0) {
        abort();
    }
    return 0;
}
