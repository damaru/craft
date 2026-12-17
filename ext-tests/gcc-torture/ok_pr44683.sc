// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr44683.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_copysign becomes an extern "C" copysign with the
// c-note: c99.sc math spellings; __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
    fn copysign(x: f64, y: f64) -> f64;
}
fn copysign_bug(x: f64) -> i32 {
    if (x != 0.0 && x * 0.5 == x) {
        return 1;
    }
    if (copysign(1.0, x) < 0.0) {
        return 2;
    } else {
        return 3;
    }
}
fn main() -> i32 {
    var x: f64 = -0.0;
    if (copysign_bug(x) != 2) {
        abort();
    }
    return 0;
}
