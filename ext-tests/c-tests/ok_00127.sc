// source: refs/c-testsuite/tests/single-exec/00127.c
// tags: portable c89
// review: ok
// c-note: the constant conditions 0 and 1 are written as comparisons
// because a SafeC if takes a bool
var c: i32 = 0;
fn main() -> i32 { unsafe {
    if (0 != 0) {
        return 1;
    } else if (0 != 0) {
    } else {
        if (1 != 0) {
            if (c != 0) {
                return 1;
            } else {
                return 0;
            }
        } else {
            return 1;
        }
    }
    return 1;
} }