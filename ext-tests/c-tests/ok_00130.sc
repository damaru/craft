// source: refs/c-testsuite/tests/single-exec/00130.c
// tags: portable c89
// review: ok
// c-note: *v on the array v is v[0]; the char comparisons cast through
// i32 because SafeC has no implicit conversions; the 2D array literal
// spells out every row (nested .. padding is not accepted); a pointer to
// an array is written ptr ([4]c_char) with parentheses; p[1][3] has no
// Index impl on ptr, so it is the dereferenced step (*(p + 1))[3]
fn main() -> i32 { unsafe {
    var arr: [2][4]c_char = [[0, 0, 0, 0], [0, 0, 0, 0]];
    var p: ptr ([4]c_char) = null;
    var q: ptr c_char = null;
    var v: [4]i32 = [0, ..];
    p = raw_ptr(arr);
    q = (&arr[1][3]) as ptr c_char;
    arr[1][3] = 2;
    v[0] = 2;
    if (arr[1][3] as i32 != 2) { return 1; }
    if ((*(p + 1))[3] as i32 != 2) { return 1; }
    if ((*q) as i32 != 2) { return 1; }
    if (v[0] != 2) { return 1; }
    return 0;
} }
