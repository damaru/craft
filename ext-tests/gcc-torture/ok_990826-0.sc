// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/990826-0.c
// tags: portable c89 needs-libc
// c-note: floor is declared in an extern "C" block.
extern "C" {
    fn abort() diverges;
    fn floor(x: f64) -> f64;
}
fn main() -> i32 {
    if (floor(0.1) != 0.0) {
        abort();
    }
    return 0;
}
