// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/funlike-3.c
// tags: portable needs-cpp
// c-note: dg-do preprocess (traditional cpp); f(x)=x is invoked with an
// c-note: unterminated argument list both inside a #if directive and at
// c-note: top level, where gcc reports "unterminated macro" (dg-error).
// c-note: SafeC has no preprocessor, so the macro and its unterminated
// c-note: invocations have no counterpart and are dropped, recording
// c-note: the two dg-errors in this note. Only main remains
// c-note: (compile-only C file, no main originally).
fn main() -> i32 {
    return 0;
}
