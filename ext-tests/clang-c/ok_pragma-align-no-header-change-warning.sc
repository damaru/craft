// source: refs/rust/src/llvm-project/clang/test/Sema/pragma-align-no-header-change-warning.c
// tags: sema pragma
// review: ok
// c-note: upstream is 5 lines, expected-no-diagnostics: it includes only
// Inputs/pragma-align-no-header-change-warning.h, which wraps
// `struct S { int x; }` in `#pragma options align=mac68k` / `align=reset`;
// the point is that including the header under -Wpragma-pack produces no
// warning about the header changing alignment state. SafeC has no pragmas
// and no header-include warning, so the well-formed ok_ file inlines the
// header's struct as a plain i32-field struct and drops both pragmas; the
// no-warning behaviour cannot be expressed in SafeC. main is added for run
// mode (C has none).
struct S { x: i32 }
fn main() -> i32 {
    var s: S = S { x: 0 };
    return s.x;
}
