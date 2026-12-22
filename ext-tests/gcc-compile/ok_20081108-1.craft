// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20081108-1.c
// tags: portable c89 gcc-ext
// c-note: the dg indirect_calls line is dropped (a harness option).
// c-note: f/g are declared extern "C". The cast of b to a pointer to
// c-note: an array of a function type (with ++a in the VLA size) is a
// c-note: value-preserving pointer cast: it is sequenced as a += 1
// c-note: first (the size side effect), then the null test on b
// c-note: selects the indirect call as if/else.
extern "C" {
    fn f() -> void;
    fn g() -> void;
}
fn h(var a: i32, b: ptr void) -> void {
    a += 1;
    if (b == null) {
        g();
    } else {
        f();
    }
}
