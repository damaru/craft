// source: refs/c-testsuite/tests/single-exec/00015.c
// tags: portable c89
fn main() -> i32 {
    var arr: [2]i32 = [0, 0];
    arr[0] = 1;
    arr[1] = 2;
    return arr[0] + arr[1] - 3;
}
