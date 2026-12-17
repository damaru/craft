// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20010114-2.c
// tags: portable c99
// c-note: <stdbool.h> bool is a SafeC primitive; the anonymous struct is
// c-note: named anon_s.
struct anon_s {
    x: i32,
    y: bool,
}
var foo: anon_s = anon_s { x: 0, y: false };