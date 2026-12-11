// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/direct2s.c
// tags: portable needs-cpp
// c-note: dg-do compile -save-temps -ansi -pedantic-errors
// c-note: -ftrack-macro-expansion=0; same test as direct2.c (directives
// c-note: resulting from macro expansion are prohibited), with -save-temps
// c-note: applied; results should be identical. Hand-expanded (SafeC has no
// c-note: preprocessor): HASH, HASHDEFINE and HASHINCLUDE expand to "#",
// c-note: "#define" and "#include", but a directive must start a line before
// c-note: expansion, so each is a stray-# error and X and Y are never
// c-note: defined (the dg-error "no macro X"/"no macro Y" uses of them in f
// c-note: are dropped instead of translated to undeclared uses). The
// c-note: #pragma GCC dependency and the null directive are dropped too.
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
