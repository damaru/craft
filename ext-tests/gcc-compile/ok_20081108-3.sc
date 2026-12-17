// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20081108-3.c
// tags: portable c89
// c-note: _Bool is spelled bool. __INT_MAX__ + 1 is spelled
// c-note: 2147483647 + 1 in an i32 local (wrapping to a nonzero
// c-note: value), converted to bool by != 0 as in C.
fn f() -> bool {
    var v: i32 = 2147483647;
    return (v + 1) != 0;
}
