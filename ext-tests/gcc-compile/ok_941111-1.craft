// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/941111-1.c
// tags: portable c89
// c-note: the local struct S is named and moved to file scope; foo
// c-note: and bar are implicit declarations normalised to extern
// c-note: i32-returning functions (results discarded).
struct S {
    i: i32,
    c: c_char
}
extern "C" {
    fn foo() -> i32;
    fn bar() -> i32;
}
fn main() -> i32 {
    var obj1: S = S { i: 0, c: 0 as c_char };
    var obj2: S = S { i: 0, c: 0 as c_char };
    foo();
    if (obj1.c != obj2.c) {
        bar();
    }
    return 0;
}
