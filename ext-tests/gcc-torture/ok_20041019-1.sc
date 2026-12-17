// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20041019-1.c
// tags: portable c89 needs-libc
// c-note: K&R definitions and implicit-int main are normalised to typed
// c-note: i32 signatures; dereferences of the local p are inside unsafe.
extern "C" {
    fn abort() -> void;
}
fn test_store_ccp(i: i32) -> i32 {
    var p: ptr i32 = null;
    var a: i32 = 0;
    var b: i32 = 0;
    var c: i32 = 0;
    if (i < 5) {
        p = (&a) as ptr i32;
    } else if (i > 8) {
        p = (&b) as ptr i32;
    } else {
        p = (&c) as ptr i32;
    }
    unsafe {
        *p = 10;
    }
    b = 3;
    unsafe {
        return *p + 2;
    }
}
fn test_store_copy_prop(i: i32) -> i32 {
    var p: ptr i32 = null;
    var a: i32 = 0;
    var b: i32 = 0;
    var c: i32 = 0;
    if (i < 5) {
        p = (&a) as ptr i32;
    } else if (i > 8) {
        p = (&b) as ptr i32;
    } else {
        p = (&c) as ptr i32;
    }
    unsafe {
        *p = i;
    }
    b = i + 1;
    unsafe {
        return *p;
    }
}
fn main() -> i32 {
    var x: i32 = 0;
    x = test_store_ccp(10);
    if (x == 12) {
        abort();
    }
    x = test_store_copy_prop(9);
    if (x == 9) {
        abort();
    }
    return 0;
}
