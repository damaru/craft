// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920928-5.c
// tags: portable c89 gcc-ext
// c-note: the empty struct b is named b_s. The function-pointer
// c-note: parameter is renamed fp (in C it is also named f, which
// c-note: would shadow the enclosing function). The implicit-int
// c-note: return is normalised to void.
struct b_s {
}
fn f(fp: () -> b_s) -> void {
    var d: b_s = fp();
}
