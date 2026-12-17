// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20010404-1.c
// tags: portable c89 needs-cpp
// c-note: INT_MIN from <limits.h> is spelled 0 - 2147483647 - 1 (no literal
// c-note: above i32 max); this compile-only fragment keeps the C division
// c-note: and modulo expressions as written.
extern "C" {
    fn bar(x: c_int) -> void;
}
fn foo() -> void {
    var a: i32 = 0 - 2147483647 - 1;
    var b: i32 = -1;
    bar((a / b) as c_int);
    bar((a % b) as c_int);
}