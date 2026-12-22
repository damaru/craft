// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr14730.c
// tags: portable c89
// c-note: The char parameter is widened to i32 for match (case 256
// c-note: cannot be a c_char pattern).
fn t(i: c_char) -> i32 {
    var v: i32 = i as i32;
    match (v) {
        1 | 7 | 10 | 14 | 9 | 256 => { return 0; }
        default => { return 1; }
    }
}
