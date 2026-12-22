// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr118623.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noipa dropped; otherwise form-for-form.
extern "C" {
    fn abort() -> void;
}
fn foo(x: i32, y: i32) -> i32 {
    var a: i32 = (1 as i32) << x;
    if ((y & a) != 0) {
        return 0;
    }
    return 5;
}
fn bar(x: i32) -> void {
    if ((((foo(x - 50, x) + x + x) & 1) == 0)) {
        abort();
    }
}
fn main() -> i32 {
    bar(63);
    return 0;
}
