// source: refs/c-testsuite/tests/single-exec/00025.c
// tags: portable c89
// review: ok
extern "C" {
    fn strlen(s: ptr const c_char) -> usize;
}
fn main() -> i32 { unsafe {
    return strlen("hello") as i32 - 5;
} }
