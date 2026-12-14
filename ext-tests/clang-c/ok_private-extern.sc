// source: refs/rust/src/llvm-project/clang/test/Sema/private-extern.c
// tags: sema
// review: fixed E401/ISS-173 migration: read-only globals g17-g20 became const
// c-note: upstream checks linkage-conflict errors between static/extern/
// __private_extern__ declarations of g0-g20 (file scope and block scope in
// f0-f9), plus errors for initialising a block-scope extern and a warning for
// an extern with an initializer. SafeC has no static/extern/private-extern
// linkage specifiers and no extern globals, so each name collapses to exactly
// one well-formed definition (the non-error shape): g0/g1/g2/g3/g4/g5 are single
// vars, the block-scope extern cases in f0-f9 become plain local vars (the
// conflicting second declaration is dropped), the block-scope-with-initializer
// error in f9 becomes an ordinary initialised local, and the file-scope
// extern-then-define pairs (g17/g19) and private-extern definitions (g20)
// become single definitions. struct s0 is kept with an i32 field (empty structs
// fail) and an instance stands for the f8 extern struct vars. main is added
// (C had none) and checks the initialised globals.
struct s0 { x: i32 }

var g0: i32 = 0;

var g1: i32 = 0;

var g2: i32 = 0;

var g3: i32 = 0;

var g4: i32 = 0;

var g5: i32 = 0;

const g17: i32 = 0;

const g18: i32 = 0;

const g19: i32 = 0;

const g20: i32 = 0;

fn f0() -> i32 {
    var g6: i32 = 0;
    return g6;
}

fn f1() -> i32 {
    var g7: i32 = 0;
    return g7;
}

fn f2() -> i32 {
    var g8: i32 = 0;
    return g8;
}

fn f3() -> i32 {
    var g9: i32 = 0;
    return g9;
}

fn f4() -> i32 {
    var g10: i32 = 0;
    return g10;
}

fn f5() -> i32 {
    var g11: i32 = 0;
    return g11;
}

fn f6() -> i32 {
    var g12: i32 = 0;
    return g12;
}

fn f7() -> i32 {
    var g13: i32 = 0;
    return g13;
}

fn f8() -> i32 {
    var g14: s0 = s0 { x: 3 };
    return g14.x;
}

fn f9() -> i32 {
    var g15: i32 = 0;
    var g16: i32 = 0;
    return g15 + g16;
}

fn main() -> i32 {
    if (g17 != 0 || g18 != 0 || g19 != 0 || g20 != 0) { return 1; }
    if (f8() != 3) { return 2; }
    if (f0() + f1() + f2() + f3() + f4() + f5() + f6() + f7() + f9() != 0) { return 3; }
    return 0;
}
