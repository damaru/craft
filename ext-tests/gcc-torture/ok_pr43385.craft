// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr43385.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_expect(x, 0) is rewritten as plain x (the value is
// c-note: identical); the empty asm ("" : "+r" (z)) is dropped, z stays
// c-note: 0; noinline attributes are dropped; e++ is inside unsafe.
var e: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn foo(x: i32, y: i32) -> void {
    if (x != 0 && y != 0) {
        unsafe {
            e += 1;
        }
    }
}
fn bar(x: i32, y: i32) -> i32 {
    if (x != 0 && y != 0) {
        return 1;
    } else {
        return 0;
    }
}
fn main() -> i32 {
    var z: i32 = 0;
    foo(z + 2, z + 1);
    unsafe {
        if (e != 1) {
            abort();
        }
    }
    foo(z + 2, z);
    unsafe {
        if (e != 1) {
            abort();
        }
    }
    foo(z + 1, z + 1);
    unsafe {
        if (e != 2) {
            abort();
        }
    }
    foo(z + 1, z);
    unsafe {
        if (e != 2) {
            abort();
        }
    }
    foo(z, z + 1);
    unsafe {
        if (e != 2) {
            abort();
        }
    }
    foo(z, z);
    unsafe {
        if (e != 2) {
            abort();
        }
    }
    if (bar(z + 2, z + 1) != 1) {
        abort();
    }
    if (bar(z + 2, z) != 0) {
        abort();
    }
    if (bar(z + 1, z + 1) != 1) {
        abort();
    }
    if (bar(z + 1, z) != 0) {
        abort();
    }
    if (bar(z, z + 1) != 0) {
        abort();
    }
    if (bar(z, z) != 0) {
        abort();
    }
    return 0;
}
