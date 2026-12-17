// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr69209.c
// tags: portable c89 gcc-ext
// c-note: The noreturn attribute on foo is dropped; foo is an extern C
// c-note: declaration. d != &f is evaluated inside unsafe through a bool
// c-note: temp.
extern "C" {
    fn foo() -> void;
}
var a: i32 = 0;
var c: i32 = 0;
var d: ptr i32 = null;
var e: i32 = 0;
fn bar() -> i32 {
    var f: i32 = 0;
    var av: i32 = 0;
    unsafe {
        av = a;
    }
    if (av != 0) {
        var ev: i32 = 0;
        unsafe {
            ev = e;
        }
        if (ev != 0) {
            foo();
        }
        foo();
    }
    var neq: bool = false;
    unsafe {
        neq = d != ((&f) as ptr i32);
    }
    if (neq) {
        foo();
    }
    var cv: i32 = 0;
    unsafe {
        cv = c;
    }
    if (cv == 0) {
        foo();
    }
    return f;
}
fn baz() -> void {
    bar();
}
