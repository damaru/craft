// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/shift.c
// tags: portable c89
// c-note: implicit int parameter and return type; the unsigned
// c-note: branch shifts in c_uint and converts back to i32.
fn foo(a: i32) -> i32 {
    if (a >= 0) {
        return ((a as c_uint) << (10 as c_uint)) as i32;
    } else {
        return a << 10;
    }
}
