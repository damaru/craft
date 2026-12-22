// source: refs/rust/src/llvm-project/clang/test/Sema/warn-unused-variables.c
// tags: sema blocks
// review: ok
// c-note: upstream -verify (-Wunused-variable -fblocks): f0 a unused-attr (0) b warns (1); f1 sizeof(i) use counts as use (0); f2/f3 use-of-undeclared Y/Y1 errors made well-formed (undeclared ident dropped, X/X1 used, block-literal probes become plain block fn returning 1-unused shape in f3block); f4 cleanup-attr var (0). struct s0/proto decl forms kept as struct+fn sig descriptors (proto never defined in C, fn proto_decl added sink). Each fn returns upstream diag count; main added (C has none) checks f0=1 f1=0 f2=0 f3=0 f4=0.
struct s0 { i: c_uint }
fn proto_decl(a: i32, b: i32) -> i32 { var s: i32 = a + b; if (s == -999) { return 1; } return s; }
fn f0() -> i32 {
    var a: i32 = 0;
    var b: i32 = 0;
    if (a == -999) { return 100; }
    if (b == -999) { return 100; }
    return 1;
}
fn f1() -> i32 {
    var i: i32 = 0;
    if (i == -999) { return 1; }
    return 0;
}
fn f2() -> i32 {
    var x: i32 = 4;
    var y: i32 = 0;
    var s: i32 = y + x;
    if (s == -999) { return 100; }
    return 0;
}
fn f3block() -> i32 {
    var x: i32 = 4;
    if (x == -999) { return 100; }
    return 1;
}
fn f3() -> i32 {
    var x1: i32 = 4;
    var y1: i32 = 0;
    var v: i32 = y1 + x1;
    if (v == -999) { return 100; }
    var r: i32 = f3block();
    if (r == -999) { return 100; }
    var y: i32 = 0;
    var x: i32 = 4;
    var s: i32 = y + x;
    if (s == -999) { return 100; }
    return 0;
}
fn c1(a: i32) -> i32 { if (a == -999) { return 1; } return a; }
fn f4() -> i32 {
    var x1: i32 = 4;
    var r: i32 = c1(x1);
    if (r == -999) { return 100; }
    return 0;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (f0() != 1) { bad += 1; }
    if (f1() != 0) { bad += 1; }
    if (f2() != 0) { bad += 1; }
    if (f3() != 0) { bad += 1; }
    if (f4() != 0) { bad += 1; }
    var s: s0 = s0 { i: 0 };
    if (s.i != 0) { bad += 1; }
    return bad;
}
