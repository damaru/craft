// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/inf-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_inff/inf/infl/huge_valf/huge_val/huge_vall become
// c-note: 1.0 / 0.0 expressions (as f32 for the float forms). long double
// c-note: maps to f64.
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var fi: f32 = (1.0 / 0.0) as f32;
    var di: f64 = 1.0 / 0.0;
    var li: f64 = 1.0 / 0.0;
    var fh: f32 = (1.0 / 0.0) as f32;
    var dh: f64 = 1.0 / 0.0;
    var lh: f64 = 1.0 / 0.0;
    if (fi + fi != fi) {
        abort();
    }
    if (di + di != di) {
        abort();
    }
    if (li + li != li) {
        abort();
    }
    if (fi != fh) {
        abort();
    }
    if (di != dh) {
        abort();
    }
    if (li != lh) {
        abort();
    }
    if (fi <= 0.0 as f32) {
        abort();
    }
    if (di <= 0.0) {
        abort();
    }
    if (li <= 0.0) {
        abort();
    }
    return 0;
}
