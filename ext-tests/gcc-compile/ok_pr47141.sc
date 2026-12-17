// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr47141.c
// tags: portable c89 needs-cpp
// c-note: __UINTPTR_TYPE__ is spelled usize. Casting the function foo
// c-note: to an integer goes through ptr void inside unsafe (E314
// c-note: workaround); the local pointer b is set from &a as in C.
fn foo(x: usize) -> i32 {
    var a: i32 = 6;
    var b: ptr i32 = null;
    b = (&a) as ptr i32;
    var bx: ptr i32 = b;
    if (x != (0 as usize)) {
        for (a = 0; a != 0; a += 1) { }
    }
    return a;
}
fn bar() -> void {
    var u: usize = 0;
    unsafe {
        u = ((&foo) as ptr void) as usize;
    }
    var r: i32 = foo(u);
}
