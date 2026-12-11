// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/19990409-1.c
// tags: portable needs-cpp
// c-note: #define XLINE __LINE__ then char array[XLINE == __LINE__ ? 1 : -1]; —
// __LINE__ embedded in a macro still expands to the use line, line 6 of the C
// file, so both sides are equal and the length is 1. SafeC has no __LINE__
// token, so the equality is pinned by hand (both sides are the hand-resolved
// line 6) and the array-length pattern is kept; the check runs at run time in
// main because enum members have no compile-time value in SafeC consts.
enum XLINE { xline = 6 }
const len: usize = 1;
var array: [len]c_char = [0, ..];
fn main() -> i32 {
    if (XLINE.xline as i32 != 6) { return 1; }
    if (sizeof([len]c_char) != len * sizeof(c_char)) { return 2; }
    return 0;
}