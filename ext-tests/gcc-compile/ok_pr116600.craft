// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr116600.c
// tags: portable c89 gcc-ext
// c-note: GNU statement expression is concretised into sequenced
// c-note: locals; __builtin_expect(e, 1) is e. The asm goto to label l
// c-note: is dropped: l is the immediately following return 0, so both
// c-note: paths return 0. foo is an extern "C" declaration.
var a: i32 = 0;
var b: i32 = 0;
extern "C" {
    fn foo() -> i32;
}
fn bar() -> i32 {
    var cp: i32 = 0;
    var d: i32 = 0;
    var ev: i32 = foo();
    unsafe {
        b = ev;
    }
    var bv: i32 = 0;
    unsafe {
        bv = b;
    }
    if (bv == 0) {
        d = 4;
    }
    cp = d;
    if (cp != 0) {
        return cp;
    }
    foo();
    var av: i32 = 0;
    unsafe {
        av = a;
    }
    if (av != 0) {
    }
    return 0;
}
fn baz() -> void {
    bar();
}
