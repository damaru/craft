// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr69740-2.c
// tags: portable c89 gcc-ext
// c-note: The inline keyword is dropped. __builtin_abort is incidental and
// c-note: becomes libc abort. The uninitialised j and k start at zero.
extern "C" {
    fn abort() -> void;
}
fn foo(p1: ptr i32, var p2: i32) -> i32 {
    var z: i32 = 0;
    unsafe {
        z = *p1;
    }
    while (z > p2) {
        p2 = 2;
    }
    return z;
}
fn main() -> i32 {
    var i: i32 = 0;
    while (true) {
        var j: i32 = 0;
        var k: i32 = 0;
        i = foo((&k) as ptr i32, 7);
        if (k != 0) {
            j = i;
        } else {
            k = j;
        }
        if (2 != j) {
            abort();
        }
    }
    return 0;
}
