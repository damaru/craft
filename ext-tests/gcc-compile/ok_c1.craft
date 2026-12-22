// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/c1.c
// tags: portable c89
// c-note: K&R definition normalised to typed parameters; unsigned
// c-note: becomes c_uint (a - 1 wraps as in C).
fn rec(a: c_uint, b: c_uint) -> c_uint {
    return a * rec(a - (1 as c_uint), b + (1 as c_uint));
}
