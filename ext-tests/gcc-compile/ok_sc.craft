// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/sc.c
// tags: portable c89
// c-note: | is not defined on bool; each comparison is converted
// c-note: to i32 first.
fn foo(a: i32, b: i32) -> i32 {
    return ((a < 0) as i32) | ((a <= 0) as i32) | ((a == 0) as i32) |
        ((a != 0) as i32) | ((a >= 0) as i32) | ((a > 0) as i32);
}
