// source: refs/rust/src/llvm-project/clang/test/Sema/pr32985.c
// tags: sema c89
// review: ok
// c-note: upstream is a gnu89 -pedantic FileCheck test (no -verify): it checks
// that `typedef const int t; const t c_i;` and `const typeof(c_i2) c_i3;` do
// NOT warn about duplicate 'const' (or typeof extension) without -pedantic,
// and DO warn with it. SafeC has no typedef-of-const globals, no typeof, and
// no -pedantic duplicate-const warning, so the well-formed ok_ file keeps
// only the declarations as plain i32 consts (c_i, c_i2, c_i3 all 0; the
// duplicate-const is collapsed to a single const). The pedantic warning
// behaviour cannot be expressed in SafeC. main is added for run mode (C has
// none).
const c_i: i32 = 0;
const c_i2: i32 = 0;
const c_i3: i32 = 0;
fn main() -> i32 { return c_i + c_i2 + c_i3; }
