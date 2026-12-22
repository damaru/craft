// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20081108-2.c
// tags: portable c89
// c-note: _Bool is spelled bool. The unsigned parameter is c_uint;
// c-note: a & 1 becomes (a & 1) != 0 for the bool return.
fn f(a: c_uint) -> bool {
    return (a & 1) != 0;
}
