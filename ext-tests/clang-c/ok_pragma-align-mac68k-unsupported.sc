// source: refs/rust/src/llvm-project/clang/test/Sema/pragma-align-mac68k-unsupported.c
// tags: sema pragma
// review: ok
// c-note: upstream is a 4-line -verify test whose only content is
// `#pragma options align=mac68k` on x86_64/i386 targets, expecting the error
// 'mac68k alignment pragma is not supported'. SafeC has no preprocessor
// pragmas at all, so the pragma (and therefore the expected error) cannot be
// expressed; the well-formed ok_ file keeps an empty shape --- just main
// returning 0 --- and the error is dropped, not encoded. main is added for
// run mode (C has none).
fn main() -> i32 { return 0; }
