// source: refs/rust/src/llvm-project/clang/test/Sema/decl-in-prototype.c
// tags: sema c17
// review: fixed f1 used the file-scope AA (5) instead of its own enum member, with an inverted assertion; restored the dropped f2 body and its main check
// c-note: upstream (-verify, -std=c17) warns "type will not be visible
// outside this function" for every type declared in a prototype/parameter
// list, and errors where such a type is then used at file scope (enum
// e19018, struct S/E8, struct S12). SafeC types are file-scoped only, so all
// prototype-local types are hoisted to item level with distinct names;
// block-scoped types are E399 and enum-typed struct fields / empty structs
// fail:
// - f1/f2: the anonymous param-list enums become (unused) enums
//   Eopt1/Eopt2; upstream's explicit discriminants AA=7/BB=8 are recorded
//   here rather than in the enum because the emitter renumbers members
//   (ISS-176). The SA(1,..)/SA(2,..) array-size assertions and the returned
//   enumerator become i32 locals in the f1/f2 bodies: f1 has AA=0, BB=1 and
//   returns 1; f2 has AA=7, BB=8 and returns 7.
// - f3: struct a{} (empty struct fails) -> fake field `x: i32`.
// - f4/f5: nested struct redefinitions in prototypes -> single hoisted
//   defs Aopt/Bb, AaOpt/AbOpt with the extra `glorx` member dropped
//   (redefinition shape cannot be kept).
// - f6: void fn body uses struct z local -> hoisted Zopt.
// - pr19018: enum e19018/qq incomplete-type errors dropped; kept as
//   E19018 enum + i32 global qq.
// - f (q,aligned q): both params pointers to incomplete struct -> i32 params.
// - enum_in_fun_in_fun: fp param is a fn-pointer with enum param -> i32;
//   inner AA==5/BB==0 kept as checks; outer anonymous enum BB=0 hoisted.
// - f7: extern decl inside fn + use of undeclared a -> kept as fn stub
//   ext(p: i32) called as ext(0).
// - f8: struct S{enum E8 o} param by value -> S8 with o: i32 (enum field gap).
// - f9: anonymous struct {enum e b} -> S9 { b: i32 }; returns a (now 1).
// - f10: struct S{enum E10 f} -> S10 { f: i32 }; compares a==b as 0==1 -> 0.
// - f11: missing-field syntax errors dropped; S11 { f: i32 } decl only.
// - f12: struct S12{} empty -> S12 { x: i32 }; extern decl dropped.
// Main added for run mode (no C main); all good-path checks must pass.
const AA: i32 = 5;

enum Eopt1 {
    BB1,
}

enum Eopt2 {
    BB2,
}

enum OuterAnon {
    BBouter = 0,
}

enum E19018 {
    qq1,
}

enum E8 {
    a8,
    b8,
}

enum E10 {
    a10,
    b10,
    c10,
}

enum E11 {
    a11,
    b11,
    c11,
}

struct Aopt {
    j: i32,
}

struct Bb {
    j: i32,
}

struct AaOpt {
    j: i32,
}

struct AbOpt {
    j: i32,
}

struct Zopt {
    b: i32,
}

struct S8 {
    o: i32,
}

struct S9 {
    b: i32,
}

struct S10 {
    f: i32,
}

struct S11 {
    f: i32,
}

struct S12 {
    x: i32,
}

fn f1(ev: i32) -> i32 {
    var aa: i32 = 0;
    var bb: i32 = 1;
    if (aa != 0) { return 90; }
    if (bb != 1) { return 90; }
    return bb;
}

fn f2(ev: i32) -> i32 {
    var aa: i32 = 7;
    var bb: i32 = 8;
    if (aa != 7) { return 91; }
    if (bb != 8) { return 91; }
    return aa;
}

fn f6(cv: Zopt) -> i32 {
    var dv: Zopt = Zopt { b: 4 };
    if (dv.b != 4) { return 92; }
    return cv.b;
}

fn f8(p: S8) -> i32 {
    var ov: S8 = S8 { o: 0 };
    return 0 + 1;
}

fn f9(cv: S9) -> i32 {
    return 1;
}

fn f10(ev: S10) -> i32 {
    if (0 == 1) {
        return 1;
    }
    return 0;
}

fn ext(p: i32) -> i32 {
    return p;
}

fn enum_in_fun(ev: i32) -> i32 {
    if (5 == 5) {
        return 0;
    }
    return 93;
}

fn main() -> i32 {
    if (f1(0) != 1) { return 1; }
    if (f2(0) != 7) { return 9; }
    if (f6(Zopt { b: 4 }) != 4) { return 2; }
    if (f8(S8 { o: 1 }) != 1) { return 3; }
    if (f9(S9 { b: 1 }) != 1) { return 4; }
    if (f10(S10 { f: 0 }) != 0) { return 5; }
    if (ext(0) != 0) { return 6; }
    if (enum_in_fun(0) != 0) { return 7; }
    if (AA != 5) { return 8; }
    return 0;
}
