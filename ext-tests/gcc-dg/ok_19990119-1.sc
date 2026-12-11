// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/19990119-1.c
// tags: portable needs-cpp
// c-note: enum { i = __LINE__\ }; — __LINE__ sits on the backslash-continuation
// line, and the standard's splicing rule makes the token belong to the line of
// `};`, which is line 6 of the C file, so i == 6 and the C ternary
// (i == 6 ? 1 : -1) yields 1, making the test's char array[1] well-formed.
// SafeC has no __LINE__ token, so the value 6 is pinned by hand and the
// array-length pattern is kept; the check runs at run time in main because
// enum members have no compile-time value in SafeC consts.
enum I { i = 6 }
const len: usize = 1;
var array: [len]c_char = [0, ..];
fn main() -> i32 {
    if (I.i as i32 != 6) { return 1; }
    if (sizeof([len]c_char) != len * sizeof(c_char)) { return 2; }
    return 0;
}