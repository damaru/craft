// expect: E608 line 4
// Regression for ISS-665: calling compile-time-only error() at run time is E608.
fn main() -> i32 {
    error("not allowed at run time");
    return 0;
}
