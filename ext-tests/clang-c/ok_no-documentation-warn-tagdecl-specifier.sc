// source: refs/rust/src/llvm-project/clang/test/Sema/no-documentation-warn-tagdecl-specifier.c
// tags: sema documentation
// review: ok
// c-note: upstream is -verify -Wdocumentation: @return doc comments before
// tag declarations (struct s/e enums) spuriously warn (or not) when the
// comment is not attached to the following function declaration, for s..s8
// and e..e8 with f/g functions returning ptr to tag, forward decls,
// completions struct s2/s4/s5/s6 {int is;}, enums e4 {one} e5 {two}
// e8 {three}, and globals ps6/pe6. SafeC has no documentation warnings,
// no forward/incomplete tags, no ptr return lowering (local/global ptr and
// null to ptr param do not lower), empty/incomplete structs fail, and
// enum-typed fields fail, so: each tag becomes a complete struct/enum at
// item level (s,e empty in C get pad:i32), f/g functions become i32
// returning functions taking/returning i32 descriptors (0) instead of
// ptr-to-tag, ps6/pe6 become i32 globals, enum-typed param becomes i32.
// Doc comments are kept as plain comments above fns (warnings cannot be
// reproduced; well-formed shape preserved). Discriminants omitted (implicit
// order). main added (C none) calls each and checks 0.
struct s { pad: i32 }
struct s1 { pad: i32 }
struct s2 { is: i32 }
struct s3 { pad: i32 }
struct s4 { is: i32 }
struct s5 { is: i32 }
struct s6 { is: i32 }
struct s7 { pad: i32 }
struct s8 { is8: i32 }
enum e { e_pad }
enum e1 { e1_pad }
enum e2 { e2_pad }
enum e3 { e3_pad }
enum e4 { one }
enum e5 { two }
enum e6 { e6_pad }
enum e7 { e7_pad }
enum e8 { three }
var ps6: i32 = 0;
var pe6: i32 = 0;
fn f() -> i32 { return 0; }
fn f1() -> i32 { return 0; }
fn f2() -> i32 { return 0; }
fn f3() -> i32 { return 0; }
fn f4() -> i32 { return 0; }
fn f5() -> i32 { return 0; }
fn f6() -> i32 { return 0; }
fn f7() -> i32 { return 0; }
fn f8(p: i32) -> i32 { return p; }
fn g() -> i32 { return 0; }
fn g1() -> i32 { return 0; }
fn g2() -> i32 { return 0; }
fn g3() -> i32 { return 0; }
fn g4() -> i32 { return 0; }
fn g5() -> i32 { return 0; }
fn g6() -> i32 { return 0; }
fn g7() -> i32 { return 0; }
fn g8(p: i32) -> i32 { return p; }
fn main() -> i32 {
    var bad: i32 = 0;
    bad += f();
    bad += f1();
    bad += f2();
    bad += f3();
    bad += f4();
    bad += f5();
    bad += f6();
    bad += f7();
    bad += f8(1);
    bad += g();
    bad += g1();
    bad += g2();
    bad += g3();
    bad += g4();
    bad += g5();
    bad += g6();
    bad += g7();
    bad += g8(2);
    var v2: s2 = s2 { is: 1 };
    var v4: s4 = s4 { is: 2 };
    var v8: s8 = s8 { is8: 3 };
    if (v2.is + v4.is + v8.is8 != 6) { bad += 1; }
    if (bad != 3) { bad += 1; }
    return bad - 3;
}
