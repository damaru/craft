// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/930926-1.c
// tags: portable c89
// c-note: the scalar brace initializer { f() } flattens to f(); test
// c-note: is renamed testfn (test is a reserved identifier).
fn f() -> i32 {
    return 0;
}
fn testfn() -> void {
    var j: i32 = f();
}
