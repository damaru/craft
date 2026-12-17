// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/921227-1.c
// tags: portable c89 needs-cpp
// c-note: the stringizing macro is folded by hand (verified with
// c99 preprocessor output in spirit): k(k(1,2)) stringizes the
// c-note: inner call text, giving "k(1,2)", and k(#) k(#undef k)
// c-note: k(x) concatenates to "##undef kx". The char * globals
// c-note: become str constants.
const s: str = "k(1,2)";
const t: str = "##undef kx";
fn f() -> void {
}
