// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20000629-1.c
// tags: portable c89
// c-note: b++ / b-- on the var parameters step inside unsafe.
struct a { x: ptr a }
fn foo(var b: ptr a) -> void {
    for (var i: i32 = 0; i < 1000; i += 1) {
        unsafe {
            (*b).x = b;
            b = b + 1;
        }
    }
}
fn bar(var b: ptr a) -> void {
    for (var i: i32 = 0; i < 1000; i += 1) {
        unsafe {
            (*b).x = b;
            b = b - 1;
        }
    }
}
