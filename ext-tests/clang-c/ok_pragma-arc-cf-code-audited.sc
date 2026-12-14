// source: refs/rust/src/llvm-project/clang/test/Sema/pragma-arc-cf-code-audited.c
// tags: sema
// review: ok
// c-note: upstream is a -verify file containing only `#pragma clang
// arc_cf_code_audited` directives (bad argument, extra tokens, unmatched
// `end`, nested `begin`, an `#include` inside the region, and an unterminated
// region at EOF, each expected-error/warning/note) plus an include of
// Inputs/pragma-arc-cf-code-audited.h. SafeC has no such pragma, so every
// pragma and the include are dropped and no declarations remain; an ok_
// test cannot keep the expected errors. main is added for the run-mode area.
fn main() -> i32 {
    return 0;
}
