// source: refs/c-testsuite/tests/single-exec/00026.c
// tags: portable c89
// review: ok
fn main() -> i32 {
    var p: str = "hello";
    return p[0] as i32 - 104;
}
