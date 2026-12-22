// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr37662.c
// tags: portable c89
// c-note: ^ and || on the boolean operands are rewritten over bools
// c-note: (xor is inequality) and converted back to 0/1.
extern "C" {
    fn baz() -> i32;
}
fn foo() -> i32 {
    return 1;
}
fn bar() -> i32 {
    var fv: i32 = foo();
    var bv: i32 = baz();
    var left: bool = fv >= 1;
    var right: bool = bv != 0;
    var res: bool = false;
    if (left != right) {
        res = true;
    }
    if (res) {
        return 1;
    }
    return 0;
}
