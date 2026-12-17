// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20040916-1.c
// tags: portable c89
fn foo(p: i32) -> c_char {
    var q: i32 = p;
    var r: bool = (p != 0) == (p == q);
    return r as c_char;
}
