// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20010518-2.c
// tags: portable c89 needs-cpp
// c-note: INT_MAX/2 from <limits.h> is the literal 1073741823; static and
// c-note: volatile are dropped; the missing return becomes return 0.
var chars_1: [1073741823]c_char = [0, ..];
var chars_2: [1]c_char = [0];
fn foo() -> i32 {
    unsafe {
        chars_1[10] = 'y' as c_char;
        chars_2[0] = 'x' as c_char;
    }
    return 0;
}