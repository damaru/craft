// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr37913.c
// tags: portable c89 gcc-ext
// c-note: noreturn attributes are dropped. bar never returns in C;
// c-note: a return 0 is added. The unused result in baz is kept.
extern "C" {
    fn foo() -> void;
}
fn bar() -> i32 {
    foo();
    return 0;
}
fn baz() -> void {
    var i: i32 = bar();
}
