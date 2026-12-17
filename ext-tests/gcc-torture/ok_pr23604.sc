// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr23604.c
// tags: portable c89 needs-libc
extern "C" {
    fn abort() -> void;
}
fn g(i: i32, j: i32) -> i32 {
    if (i > -1) {
        if (i < 2) {
            if (i != j) {
                if (j != 0) {
                    return 0;
                }
            }
        }
    }
    return 1;
}
fn main() -> i32 {
    if (g(1, 0) == 0) {
        abort();
    }
    return 0;
}
