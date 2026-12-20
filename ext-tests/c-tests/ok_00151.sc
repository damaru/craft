// source: refs/c-testsuite/tests/single-exec/00151.c
// tags: portable c99
// review: ok
// c-note: the first dimension is inferred as 2; the designated initialisers
// are written out: [3] = 6, 7 sets indices 3 and 4, {[4] = 7,} sets only
// index 4; SafeC array literals must fill every dimension, so the missing
// middle row of each half is the zero row C would zero-fill; arr[0][1][4]
// and arr[1][1][4] are both 7, so the test returns 0
var arr: [2][3][5]i32 = [
    [[0, 0, 3, 5, 0], [1, 0, 0, 6, 7], [0, 0, 0, 0, 0]],
    [[1, 2, 0, 0, 0], [0, 0, 0, 0, 7], [0, 0, 0, 0, 0]],
];
fn main() -> i32 { unsafe {
    return (!(arr[0][1][4] == arr[1][1][4])) as i32;
} }
