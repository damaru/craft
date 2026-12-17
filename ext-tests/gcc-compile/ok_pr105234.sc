// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr105234.c
// tags: portable c89 gcc-ext
// c-note: static inline/always_inline are dropped; the
// c-note: #pragma GCC push_options/pop_options pair around bar is
// c-note: dropped (SafeC has no such pragma).
fn foo(x: i32) -> i32 {
    return x + 1;
}
fn bar(x: i32) -> i32 {
    return x + 2;
}
fn baz(x: i32) -> i32 {
    return x + 3;
}
fn qux() -> i32 {
    return foo(bar(baz(42)));
}
