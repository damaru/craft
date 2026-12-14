// source: refs/rust/src/llvm-project/clang/test/Sema/unknown-attributes.c
// tags: sema
// review: ok
// c-note: upstream is -verify -Wunknown-attributes (C and C++): f1 with
// [[gmu::deprected]], f2 [[gmu::deprecated]], f3 [[gnu::deprected]] and
// f4 [[deprected]] warn "unknown attribute ... ignored; did you mean ...?";
// f5 [[using gnu : deprected]] is a C expected-error plus unknown-attribute
// warnings. SafeC has no [[...]] attributes at all and an ok_ file must
// check clean, so the attributes are dropped and f1-f5 keep their
// no-attribute shape as plain i32-returning fns returning 0. fn main
// added for run mode (C has none) and checks every folded value.
fn f1_fn() -> i32 { return 0; }
fn f2_fn() -> i32 { return 0; }
fn f3_fn() -> i32 { return 0; }
fn f4_fn() -> i32 { return 0; }
fn f5_fn() -> i32 { return 0; }
fn main() -> i32 {
    var bad: i32 = 0;
    if (f1_fn() != 0) { bad += 1; }
    if (f2_fn() != 0) { bad += 1; }
    if (f3_fn() != 0) { bad += 1; }
    if (f4_fn() != 0) { bad += 1; }
    if (f5_fn() != 0) { bad += 1; }
    return bad;
}
