// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/inf-3.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_huge_val/huge_valf/huge_vall become 1.0 / 0.0 expressions
// c-note: (as f32 for the float forms). long double maps to f64.
// c-note: The fn named test is renamed testv (test is reserved).
extern "C" {
    fn abort() -> void;
}
fn testv(f: f64, i: f64) -> void {
    if (f == (1.0 / 0.0)) {
        abort();
    }
    if (f == (-(1.0 / 0.0))) {
        abort();
    }
    if (i == (-(1.0 / 0.0))) {
        abort();
    }
    if (i != (1.0 / 0.0)) {
        abort();
    }
    if (f >= (1.0 / 0.0)) {
        abort();
    }
    if (f > (1.0 / 0.0)) {
        abort();
    }
    if (i > (1.0 / 0.0)) {
        abort();
    }
    if (f <= (-(1.0 / 0.0))) {
        abort();
    }
    if (f < (-(1.0 / 0.0))) {
        abort();
    }
}
fn testf(f: f32, i: f32) -> void {
    if (f == ((1.0 / 0.0) as f32)) {
        abort();
    }
    if (f == (-((1.0 / 0.0) as f32))) {
        abort();
    }
    if (i == (-((1.0 / 0.0) as f32))) {
        abort();
    }
    if (i != ((1.0 / 0.0) as f32)) {
        abort();
    }
    if (f >= ((1.0 / 0.0) as f32)) {
        abort();
    }
    if (f > ((1.0 / 0.0) as f32)) {
        abort();
    }
    if (i > ((1.0 / 0.0) as f32)) {
        abort();
    }
    if (f <= (-((1.0 / 0.0) as f32))) {
        abort();
    }
    if (f < (-((1.0 / 0.0) as f32))) {
        abort();
    }
}
fn testl(f: f64, i: f64) -> void {
    if (f == (1.0 / 0.0)) {
        abort();
    }
    if (f == (-(1.0 / 0.0))) {
        abort();
    }
    if (i == (-(1.0 / 0.0))) {
        abort();
    }
    if (i != (1.0 / 0.0)) {
        abort();
    }
    if (f >= (1.0 / 0.0)) {
        abort();
    }
    if (f > (1.0 / 0.0)) {
        abort();
    }
    if (i > (1.0 / 0.0)) {
        abort();
    }
    if (f <= (-(1.0 / 0.0))) {
        abort();
    }
    if (f < (-(1.0 / 0.0))) {
        abort();
    }
}
fn main() -> i32 {
    testv(34.0, 1.0 / 0.0);
    testf(34.0 as f32, (1.0 / 0.0) as f32);
    testl(34.0, 1.0 / 0.0);
    return 0;
}
