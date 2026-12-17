// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr42299.c
// tags: portable c89 needs-libc
// c-note: dg -g line dropped. bar is a declaration-only extern "C" fn.
// c-note: The goto lab is kept inside unsafe (check mode). y is a var
// c-note: parameter because the body assigns to it.
extern "C" {
    fn bar() -> void;
}
fn foo(x: i32, var y: i32) -> i32 {
    unsafe {
        if (y != 0) {
            goto lab;
        }
        if (x != 0) {
            y = 0;
        }
        if (y != 0) {
            goto lab;
        }
        y = 0;
    lab:
        return y;
    }
    return y;
}
fn baz(x: i32, var y: i32) -> void {
    y = foo(x, y);
    if (y != 0) {
        bar();
    }
}
