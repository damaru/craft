// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920626-1.c
// tags: portable c89 gcc-ext
// c-note: K&R definition normalised: x is unsigned (c_uint, its
// c-note: implicit-int return type becomes i32). The negative shift
// c-note: count is UB in C; it is kept as written for this
// c-note: compile-only test.
fn f(x: c_uint) -> i32 {
    return (x >> -5) as i32;
}
