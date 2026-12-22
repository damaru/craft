// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr89399.c
// tags: portable c89
extern "C" {
    fn bar() -> i32;
}
var s: c_short = 0;
fn foo() -> i32 {
    unsafe {
        s = bar() as c_short;
        return s as i32;
    }
}
