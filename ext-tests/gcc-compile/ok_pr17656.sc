// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr17656.c
// tags: portable c89 needs-libc
// c-note: sprintf comes from cinclude stdio.h (its c_int result is
// c-note: discarded as in C). The "" branches are selected through a
// c-note: local [1]c_char array (a string literal does not coerce to a
// c-note: ptr const c_char variable); uninitialised buf becomes null.
use io = cinclude("stdio.h");
fn foo(i: i32, j: i32) -> i32 {
    var buf: ptr c_char = null;
    var str_p: ptr const c_char = null;
    var empty_arr: [1]c_char = [0];
    if (i != 0) {
        str_p = (&empty_arr[0]) as ptr const c_char;
    } else if (j != 0) {
        str_p = (&empty_arr[0]) as ptr const c_char;
    } else {
        return 1;
    }
    io.sprintf(buf, str_p);
    return 0;
}
