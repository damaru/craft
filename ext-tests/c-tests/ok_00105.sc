// source: refs/c-testsuite/tests/single-exec/00105.c
// tags: portable c89
// review: ok
fn main() -> i32 {
    var i: i32 = 0;
    for (i = 0; i < 10; i += 1) {
        if (i == 0) { continue; }
    }
    return 0;
}
