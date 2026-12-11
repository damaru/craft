// source: refs/c-testsuite/tests/single-exec/00058.c
// tags: portable c89
// review: ok
// c-note: the two adjacent string literals "abc" "def" are concatenated
fn main() -> i32 {
    var s: str = "abcdef";
    if (s[0] as i32 != ('a' as c_char) as i32) { return 1; }
    if (s[1] as i32 != ('b' as c_char) as i32) { return 2; }
    if (s[2] as i32 != ('c' as c_char) as i32) { return 3; }
    if (s[3] as i32 != ('d' as c_char) as i32) { return 4; }
    if (s[4] as i32 != ('e' as c_char) as i32) { return 5; }
    if (s[5] as i32 != ('f' as c_char) as i32) { return 6; }
    if (s[6] as i32 != 0) { return 7; }
    return 0;
}
