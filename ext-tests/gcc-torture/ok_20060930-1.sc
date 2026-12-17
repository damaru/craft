// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20060930-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline)) is dropped; the if (e > 0) e = -e
// c-note: normalisation moves inside the loop (idempotent after the
// c-note: first iteration); bar falls off the end in
// c-note: C, so an explicit return 0 is added (the caller ignores it);
// c-note: bb2/bb5 are zero-initialised (assigned before use in C).
extern "C" {
    fn abort() -> void;
}
fn bar(a: i32, b: i32) -> i32 {
    if (b != 1) {
        abort();
    }
    return 0;
}
fn foo(e0: i32, n: i32) -> void {
    var e: i32 = e0;
    for (var i: i32 = 0; i < n; i += 1) {
        var bb2: i32 = 0;
        var bb5: i32 = 0;
        if (e > 0) {
            e = -e;
        }
        if (e >= 0) {
            bb2 = 0;
            bb5 = 0;
        } else {
            bb5 = -e;
            bb2 = bb5;
        }
        bar(bb5, bb2);
    }
}
fn main() -> i32 {
    foo(1, 1);
    return 0;
}
