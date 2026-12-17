// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920902-1.c
// tags: portable c89
// c-note: K&R definition normalised: x is unsigned char. The forward
// c-note: prototype void f(int); is dropped (SafeC has no forward
// c-note: function declarations; the definition stands alone).
fn f(x: c_uchar) -> void {
}
