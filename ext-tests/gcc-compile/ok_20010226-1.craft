// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20010226-1.c
// tags: portable c89 gcc-ext
// c-note: the nested function bar is lifted to item level; its capture
// c-note: of a becomes the file-scope saved_a, set before the f3 call and
// c-note: read inside unsafe. The trampolines requirement is dropped
// c-note: with the lift.
var saved_a: ptr void = null;
extern "C" {
    fn f1(a: ptr void) -> void;
    fn f3(a: ptr void, cb: (ptr void) -> void) -> void;
    fn f2(c: ptr void) -> void;
}
fn bar_lifted(c: ptr void) -> void {
    unsafe {
        var saved: ptr void = saved_a;
        if (c == saved) {
            f2(c);
        }
    }
}
fn foo(a: ptr void, b: i32) -> i32 {
    if (b == 0) {
        f1(a);
        return 1;
    }
    if (b != 0) {
        unsafe {
            saved_a = a;
        }
        f3(a, bar_lifted);
    }
    return 0;
}