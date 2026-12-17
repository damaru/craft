// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/BUG24.c
// tags: portable c89
// c-note: foo is defined before main (SafeC has no forward
// c-note: declarations), so the two functions are reordered. K&R
// c-note: definition normalised; the implicit-int foo returns i32
// c-note: with a return 0 added (its value is discarded). Struct
// c-note: tag ack is renamed ack_s (tags and values share a
// c-note: namespace with the field/parameter names). main falls
// c-note: off the end; return 0 added.
struct ack_s {
    a: c_char,
    b: c_char,
    c: c_char
}
fn foo(c: ack_s) -> i32 {
    return 0;
}
fn main() -> i32 {
    var bad: ack_s = ack_s { a: 0, b: 0, c: 0 };
    foo(bad);
    return 0;
}
