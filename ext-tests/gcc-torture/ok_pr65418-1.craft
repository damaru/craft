// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr65418-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: volatile on the loop variable is dropped; noinline/
// c-note: noclone dropped; the boolean expected value is written
// c-note: as an if expression yielding 1/0; __builtin_abort
// c-note: becomes abort from an extern "C" block.
extern "C" {
    fn abort() -> void;
}
fn foo_fn(x: i32) -> i32 {
    if (x == -216 || x == -132 || x == -218 || x == -146) {
        return 1;
    }
    return 0;
}
fn main() -> i32 {
    for (var i: i32 = -230; i < -120; i += 1) {
        var expv: i32 = if (i == -216 || i == -132 || i == -218 || i == -146) { 1 } else { 0 };
        if (foo_fn(i) != expv) {
            abort();
        }
    }
    return 0;
}
