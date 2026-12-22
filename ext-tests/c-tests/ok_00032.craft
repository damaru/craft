// source: refs/c-testsuite/tests/single-exec/00032.c
// tags: portable c89
// review: fixed reset to &arr[0] before the ++p block; the extra check read arr[-1]
// c-note: p++, p--, ++p, --p are written as p = p + 1 / p = p - 1
fn main() -> i32 { unsafe {
    var arr: [2]i32 = [0, 0];
    var p: ptr i32 = null;
    arr[0] = 2;
    arr[1] = 3;
    p = raw_ptr(arr);
    if (*p != 2) { return 1; }
    p = p + 1;
    if (*p != 3) { return 2; }
    p = raw_ptr(arr) + 1;
    if (*p != 3) { return 1; }
    p = p - 1;
    if (*p != 2) { return 2; }
    p = p - 1;
    p = raw_ptr(arr);
    p = p + 1;
    if (*p != 3) { return 1; }
    p = raw_ptr(arr) + 1;
    p = p - 1;
    if (*p != 2) { return 1; }
    return 0;
} }
