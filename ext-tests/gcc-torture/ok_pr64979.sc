// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr64979.c
// tags: portable c99 needs-libc gcc-ext
// c-note: va_list/va_start/va_arg/va_end have no SafeC equivalent:
// c-note: foo/bar are concretised to the single call in main, the
// c-note: variadic arguments become explicit parameters in order
// c-note: (first consumed by foo as n, the rest checked by bar as
// c-note: 0..9 then 0.5); the n == 0 null-ap branch becomes has == 0
// c-note: with zero arguments. Attributes dropped; builtin abort.
extern "C" {
    fn abort() -> void;
}
fn bar_fn(has: i32, v0: i32, v1: i32, v2: i32, v3: i32, v4: i32, v5: i32, v6: i32, v7: i32, v8: i32, v9: i32, dv: f64) -> void {
    if (has != 0) {
        if (v0 != 0) {
            abort();
        }
        if (v1 != 1) {
            abort();
        }
        if (v2 != 2) {
            abort();
        }
        if (v3 != 3) {
            abort();
        }
        if (v4 != 4) {
            abort();
        }
        if (v5 != 5) {
            abort();
        }
        if (v6 != 6) {
            abort();
        }
        if (v7 != 7) {
            abort();
        }
        if (v8 != 8) {
            abort();
        }
        if (v9 != 9) {
            abort();
        }
        if (dv != 0.5) {
            abort();
        }
    }
}
fn foo_fn(x: i32, n: i32, v0: i32, v1: i32, v2: i32, v3: i32, v4: i32, v5: i32, v6: i32, v7: i32, v8: i32, v9: i32, dv: f64) -> void {
    if (n == 0) {
        bar_fn(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.0);
    } else {
        bar_fn(1, v0, v1, v2, v3, v4, v5, v6, v7, v8, v9, dv);
    }
}
fn main() -> i32 {
    foo_fn(100, 1, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0.5);
    return 0;
}
