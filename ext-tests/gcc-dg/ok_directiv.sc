// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/directiv.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -pedantic; tests directive syntax and error
// c-note: recovery (directive name not expanded, # first on line,
// c-note: form feed / vertical tab warnings, null directive, newlines
// c-note: end directives). SafeC has no preprocessor, so the directives
// c-note: are resolved by hand: #foo/EMPTY (expand of define) is invalid,
// c-note: text before #define bar means bar is undefined (#error dropped),
// c-note: the ff/vt directives and null directive define/drop tokens that
// c-note: vanish, and the unterminated func( invocation in #if is an error
// c-note: with no translation. Nothing but the func macro definition (never
// c-note: used) remains, so only an empty main is emitted.
fn main() -> i32 {
    return 0;
}
