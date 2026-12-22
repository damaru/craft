// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20010202-1.c
// tags: portable c99
// c-note: the prototype is dropped (definition only); the VLA parameter
// c-note: m[1][n] has no fixed size to concretise to (no call site), so it
// c-note: decays to a ptr c_char; the missing return becomes return 0.
fn foo(n: i32, m: ptr c_char) -> i32 {
    return 0;
}