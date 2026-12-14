// source: refs/rust/src/llvm-project/clang/test/Sema/attr-retain.c
// tags: sema
// review: fixed E401 migration: 1 read-only global `tentative` became const
// c-note: upstream expects warnings: retain on extern non-definition arrays
// is ignored, on a struct type and on a plain local it does not apply, and
// an unused retain-only static function warns; retain+used, a retained
// definition, and attribute merging across tentative/extern/redefinition
// declarations are accepted. SafeC has no retain/used attributes, so they
// are dropped everywhere: test1/test2/test3 become plain locals (item-level
// str globals and const-array globals do not lower), the empty retained
// struct s gains an i32 field (empty structs fail), foo keeps its static-
// storage shape via locals a/b with the retained local folded in, f0/f1/f2
// become plain functions (f1 is called so it is not dead), and the four
// tentative declarations collapse to one var tentative. main added; the C
// test is -fsyntax-only with no main.
struct s { dummy: i32 }
const tentative: i32 = 0;

fn foo() -> void {
    var a: i32 = 0;
    var b: i32 = 0;
    if (a != 0) { }
    if (b != 0) { }
}

fn f0() -> void {}
fn f1() -> void {}
fn f2() -> void {}

fn main() -> i32 {
    var bad: i32 = 0;
    var test1: str = "";
    var test2: str = "";
    var test1s: str = "x";
    var test2s: str = "x";
    var test3s: str = "x";
    if (test1s[0] != 120) { bad += 1; }
    if (test2s[0] != 120) { bad += 1; }
    if (test3s[0] != 120) { bad += 1; }
    var sv: s = s { dummy: 0 };
    if (sv.dummy != 0) { bad += 1; }
    foo();
    f0();
    f1();
    f2();
    if (tentative != 0) { bad += 1; }
    return bad;
}
