// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030404-1.c
// tags: portable c89 needs-libc
// c-note: uninitialised C locals i and j are zero-initialised (their values
// c-note: do not affect the loop outcome); k++ becomes k += 1.
extern "C" {
    fn abort() diverges;
}
fn main() -> i32 {
    var i: i32 = 0;
    var j: i32 = 0;
    var k: i32 = 0;
    while (k < 10) {
        k += 1;
        if (j > i) {
            j = 5;
        } else {
            j = 3;
        }
    }
    if (k != 10) {
        abort();
    }
    return 0;
}
