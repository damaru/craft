// source: refs/rust/src/llvm-project/clang/test/Sema/attr-warning.c
// tags: sema
// review: ok
// c-note: upstream is -verify for the GCC warning/error attributes:
// good0/good1 accepted (good1 with repeated/redeclared warning), but
// missing args on bad0, warning on param bad1 and on a statement in
// bad2, non-string argument on bad3, warning+error together on bad4,
// and warning not on the first declaration of foo all error. SafeC
// has no warning/error attributes, so they are all dropped; every bad
// case is made well formed in place: bad0/bad3/bad4 are plain fns,
// bad1's attribute drops leaving a plain i32 param, bad2 loses the
// attribute statement, foo collapses to one definition (with the
// repeated good1 definitions collapsed to a single body). main is
// added for run mode; the C test has none.
fn good0() -> i32 { return 0; }

fn bad0() -> i32 { return 1; }

fn bad1(param: i32) -> i32 { return param; }

fn bad2() -> void { }

fn bad3() -> i32 { return 3; }

fn good1() -> i32 { return 1; }

fn bad4() -> i32 { return 4; }

fn foo() -> i32 { return 5; }

fn main() -> i32 {
    if (good0() != 0) { return 1; }
    if (bad0() != 1) { return 2; }
    if (bad1(7) != 7) { return 3; }
    bad2();
    if (bad3() != 3) { return 4; }
    if (good1() != 1) { return 5; }
    if (bad4() != 4) { return 6; }
    if (foo() != 5) { return 7; }
    return 0;
}
