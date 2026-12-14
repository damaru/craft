// source: refs/rust/src/llvm-project/clang/test/Sema/attr-section.c
// tags: sema
// review: fixed E401 migration: 6 read-only globals `x`, `y`, `c`, ... (+3 more) became const; 1 access wrapped in the statement form `unsafe { ... }`; var global `_r_debug` kept mutable
// c-note: upstream runs -verify on x86_64-apple-darwin9: a non-string
// section argument errors, a mach-o specifier without "segment,section"
// errors, section on a plain local or an enum errors, a conflicting
// redeclaration warns, and section type conflicts between a function and a
// variable in the same section error in both orders; matching redeclarations
// and a section on an extern redeclared variable are accepted (the latter
// warns). SafeC has no section attribute and no mach-o sections, so the
// attribute is dropped everywhere: x/y keep their base types, test_() (renamed: `test` is reserved, E114) drops
// its invalid plain-local n1 and keeps n2 (a static-local shape, folded to
// a plain local since assigning/declaring static locals has no SafeC
// equivalent beyond a local), test2/test3/test4/test5/test6 collapse to one
// definition each, enum e becomes a plain enum, b folds from &a to a plain
// i32 (global ptr does not lower), c keeps its single definition, with_init
// and no_init become plain consts, r_debug gains a dummy i32 field (empty
// structs fail), and the four section-conflict pairs keep both members as
// unrelated declarations. main added; the C test is -fsyntax-only.
enum e { one }
struct r_debug { dummy: i32 }
const x: i32 = 0;
const y: i32 = 0;
const c: i32 = 0;
const a_: i32 = 0;
const b: i32 = 0;
const with_init: i32 = 1;
const no_init: i32 = 0;
var _r_debug: r_debug = r_debug { dummy: 0 };
const const_global_var: i32 = 10;
const mut_global_var: i32 = 10;
const global_seg5sec5: i32 = 10;
const global_seg6sec6: i32 = 10;

fn test_() -> void {
    var n2: i32 = 0;
    if (n2 != 0) { }
}
fn test2() -> void {}
fn test3() -> void {}
fn test4() -> void {}
fn test5() -> void {}
fn test6() -> void {}

fn main() -> i32 {
    var bad: i32 = 0;
    test_();
    test2();
    test3();
    test4();
    test5();
    test6();
    if (x != 0) { bad += 1; }
    if (y != 0) { bad += 1; }
    if (c != 0) { bad += 1; }
    if (a_ != 0) { bad += 1; }
    if (b != 0) { bad += 1; }
    if (with_init != 1) { bad += 1; }
    unsafe { if (_r_debug.dummy != 0) { bad += 1;  }}
    if (const_global_var != 10) { bad += 1; }
    if (mut_global_var != 10) { bad += 1; }
    if (global_seg5sec5 != 10) { bad += 1; }
    if (global_seg6sec6 != 10) { bad += 1; }
    if (e.one as i32 != 0) { bad += 1; }
    return bad;
}
