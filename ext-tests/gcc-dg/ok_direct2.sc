// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/direct2.c
// tags: portable needs-cpp
// c-note: dg-do compile -ftrack-macro-expansion=0; tests the prohibition on
// c-note: directives which result from macro expansion. Hand-expanded (SafeC
// c-note: has no preprocessor): HASH, HASHDEFINE and HASHINCLUDE expand to
// c-note: "#", "#define" and "#include", but a directive must start a line
// c-note: before expansion, so each is a stray-# error and X and Y are never
// c-note: defined (the dg-error "no macro X"/"no macro Y" uses of them in f
// c-note: are dropped instead of translated to undeclared uses). The
// c-note: #pragma GCC dependency and the null directive are dropped too, and
// c-note: slashstar/starslash paste to /* and */ only with a warning, so
// c-note: they stay a comment in C (the dg-error "not a comment" line).
// c-note: Translations of the resync declarations and the g1/g2 bodies are
// c-note: kept; void f is kept with its X/Y initialisers dropped, and a main
// c-note: is added (compile-only C file, no main originally).
var resync_parser_1: i32 = 0;
var resync_parser_2: i32 = 0;
fn g1() -> void {
    var resync_parser_3: i32 = 0;
    return;
}
fn g2() -> void {
    var resync_parser_4: i32 = 0;
    return;
}
fn f() -> void {
    var i: i32 = 0;
    var j: i32 = 0;
    return;
}
fn main() -> i32 {
    return 0;
}
