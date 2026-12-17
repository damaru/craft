// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr68841.c
// tags: portable c89 needs-libc
// c-note: static inline dropped; the dereference of the ptr
// c-note: parameter in foo is inside unsafe.
extern "C" {
    fn abort() -> void;
}
fn foo(x: ptr i32, y: i32) -> i32 {
    unsafe {
        var z: i32 = *x;
        while (y > z) {
            z *= 2;
        }
        return z;
    }
}
fn main() -> i32 {
    var i: i32 = 1;
    while (i < 17) {
        var j: i32 = foo((&i) as ptr i32, 7);
        var k: i32 = 0;
        if (i >= 7) {
            k = i;
        } else if (i >= 4) {
            k = 8 + (i - 4) * 2;
        } else if (i == 3) {
            k = 12;
        } else {
            k = 8;
        }
        if (j != k) {
            abort();
        }
        i += 1;
    }
    return 0;
}
