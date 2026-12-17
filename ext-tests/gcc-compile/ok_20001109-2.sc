// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20001109-2.c
// tags: portable c89 gcc-ext
// c-note: extern struct foo bar becomes a zero-initialised var global (SafeC
// c-note: has no extern globals); __alignof__(bar) is alignof(typeof(bar))
// c-note: and __alignof__(int) is alignof(i32), so the ternary length is 1.
struct foo {
    a: i32,
}
var bar: foo = foo { a: 0 };
var tst: [1]i32 = [0];