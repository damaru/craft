// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr64957.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noinline/noclone attributes are dropped; each bitwise
// c-note: level stays parenthesised; __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
}
fn foo_fn(b: i32) -> i32 {
    return (((b ^ 5) | 1) ^ 5) | 1;
}
fn bar_fn(b: i32) -> i32 {
    return (((b ^ ~5) & ~1) ^ ~5) & ~1;
}
fn main() -> i32 {
    for (var i: i32 = 0; i < 16; i += 1) {
        if (foo_fn(i) != (i | 1) || bar_fn(i) != (i & ~1)) {
            abort();
        }
    }
    return 0;
}
