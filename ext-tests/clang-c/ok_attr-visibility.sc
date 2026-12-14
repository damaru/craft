// source: refs/rust/src/llvm-project/clang/test/Sema/attr-visibility.c
// tags: sema
// review: fixed E401 migration: 3 read-only globals `test7`, `x`, `pr17105` became const; earlier review: restored the dropped PR17105 declaration
// c-note: upstream is -verify on visibility/type_visibility: protected
// on test3 warns (unsupported target), conflicting redeclarations of
// test4/test5/test6/test7 error, visibility on typedef bar warns as
// ignored, type_visibility on variable x errors, and a pragma clang
// attribute push/pop around func is accepted. SafeC has no visibility
// attributes or pragmas, so all attributes are dropped, the conflicting
// redeclarations collapse to one plain declaration each, test7/bar/x/PR17105
// become plain var/type items, and func is a plain function. main is
// added for run mode; the C test has none.
fn test0() -> void { }
fn test1() -> void { }
fn test2() -> void { }
fn test3() -> void { }

struct test4 { x: i32 }
struct test5 { x: i32 }

fn test6() -> void { }

const test7: i32 = 0;

type bar = i32;

const x: i32 = 0;

const pr17105: i32 = 0;

fn func() -> void { }

fn main() -> i32 {
    var t4: test4 = test4 { x: 1 };
    var t5: test5 = test5 { x: 2 };
    var b: bar = 3;
    func();
    if (t4.x != 1) { return 1; }
    if (t5.x != 2) { return 2; }
    if (b != 3) { return 3; }
    return test7 + x + pr17105;
}
