// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr23941.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __FLT_MIN__ / 2.0 is folded to the decimal literal
// c-note: 5.877471754111438e-39 (exactly 2^-127 as f64). The var
// c-note: global d is read in main inside unsafe.
extern "C" {
    fn abort() -> void;
}
var d: f64 = 5.877471754111438e-39;
fn main() -> i32 {
    var x: f64 = 5.877471754111438e-39;
    unsafe {
        if (x != d) {
            abort();
        }
    }
    return 0;
}
