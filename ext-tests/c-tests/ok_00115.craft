// source: refs/c-testsuite/tests/single-exec/00115.c
// tags: portable c89 needs-cpp
// review: ok
// c-note: the macro B is "b"; the concatenated literal "a" "b" "c" becomes
// one str; s[3] is the zero byte
var s: str = "abc";
fn main() -> i32 { unsafe {
    if (s[0] as i32 != ('a' as c_char) as i32) { return 1; }
    if (s[1] as i32 != ('b' as c_char) as i32) { return 2; }
    if (s[2] as i32 != ('c' as c_char) as i32) { return 3; }
    if (s[3] as i32 != 0) { return 4; }
    return 0;
} }
