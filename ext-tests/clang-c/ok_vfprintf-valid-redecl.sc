// source: refs/rust/src/llvm-project/clang/test/Sema/vfprintf-valid-redecl.c
// tags: sema
// review: ok
// c-note: upstream is -fsyntax-only -verify -pedantic -std=c99 in two runs:
// with PREDECLARE a definition `int vfprintf(void) { return 0; }` before any
// other declaration (PR16344), otherwise just the declaration
// `int vfprintf();` (PR4290). Both runs carry only expected-warnings (the
// deprecated no-prototype declaration and the missing <stdio.h> inclusion),
// no errors, so the ok_ file merges the declaration and the definition into
// the single SafeC definition `fn vfprintf() -> i32 { return 0; }` (SafeC
// cannot redeclare the same function, and a no-parameter stub keeps the
// shape of both runs; the missing-header and no-prototype warnings have no
// SafeC form and are dropped so the file checks clean). main is added (the
// C test has none), calls vfprintf() and checks the stub result.
fn vfprintf() -> i32 { return 0; }

fn main() -> i32 {
    if (vfprintf() != 0) { return 1; }
    return 0;
}
