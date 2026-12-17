// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/call386.c
// tags: portable c89
// c-note: empty-parameter definitions normalised: foo is void with
// c-note: no parameters, main returns i32.
fn foo() -> void {
}
fn main() -> i32 {
    for (var i: i32 = 100000; i >= 0; i -= 1) {
        foo();
        foo();
        foo();
        foo();
        foo();
        foo();
        foo();
        foo();
        foo();
        foo();
    }
    return 0;
}
