// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/directive.c
// tags: portable needs-cpp
// c-note: dg-do preprocess (-traditional-cpp); tests basic directive
// c-note: processing (HASH object macro, #error, indented directives
// c-note: unrecognised, invalid directive, comments as separators in a
// c-note: directive). SafeC has no preprocessor and no traditional mode,
// c-note: so the directives are resolved by hand: HASH expands to a lone
// c-note: # (null directive, dropped); the #error line is the traditional
// c-note: dg-error (mapped to error("bad"), inert at item level as in
// c-note: ok_20000209-1.sc); the indented #if 0 is plain text (dropped);
// c-note: #wrong is invalid (dropped); foo=2, bar=+3, foobar=6 define
// c-note: macros that are used only in the checked #if 2 + 3 != 5, which
// c-note: holds false, so no declarations remain. Only the inert
// c-note: error("bad") call and an empty main are emitted.
error("bad");
fn main() -> i32 {
    return 0;
}
