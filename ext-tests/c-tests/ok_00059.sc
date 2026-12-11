// source: refs/c-testsuite/tests/single-exec/00059.c
// tags: portable c89
fn main() -> i32 {
    if (('a' as c_char) as i32 != 97) { return 1; }
    return 0;
}
