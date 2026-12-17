// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr60071.c
// tags: portable c89 gcc-ext
// c-note: __builtin_expect(e, 0) is rewritten as e (the expected
// c-note: value is dropped). foo falls off the end in C when the
// c-note: condition is false; return 0 is added. ~(unsigned)0
// c-note: shifted right is computed in c_uint (the shift count is
// c_uint-typed) and cast to i32.
fn foo(cls: i32, sign: i32) -> i32 {
    if (cls == 4) {
        var mx: i32 = ((~(0 as c_uint)) >> (1 as c_uint)) as i32;
        if (sign != 0) {
            return (0 - mx) - 1;
        }
        return mx;
    }
    return 0;
}
