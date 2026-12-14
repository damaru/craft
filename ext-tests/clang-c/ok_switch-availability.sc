// source: refs/rust/src/llvm-project/clang/test/Sema/switch-availability.c
// tags: sema availability
// review: ok
// c-note: upstream -verify (-Wswitch -Wreturn-type, x86_64 macOS): four
// enums whose enumerators carry availability attributes (unavailable,
// deprecated, introduced in the far future, [[deprecated]]) switched
// over with empty bodies; clang warns about enumeration values not
// handled in switch (deprecated/unavailable enumerators still count as
// unhandled, the unavailable one alone does not warn) and, for
// testSwitchFour, about the missing return on the Blue path.
// SafeC has no availability/deprecated attributes and `match` does not
// lower (E600-slice), so each enum keeps its enumerators (attributes
// dropped, recorded here) as i32 enums and each switch becomes an
// if-chain still taking the enum-typed parameter: testSwitchOne and
// testSwitchThree are empty bodies returning void (the unhandled-value
// warning cases); testSwitchTwo keeps its empty body. testSwitchFour
// keeps cases Red->1, Green->2 and gains the well-formed tail upstream
// lacks: Blue (and any other value) returns 3, which is exactly the
// case testSwitchFourCovered adds explicitly (case Blue -> 3).
// testSwitchFourCovered is kept identical in shape. Both testSwitchFour
// fns return i32 as upstream. main added (C test has none) checks Red/
// Green/Blue through the covered fn and the tail of the uncovered one.
enum SwitchOne { Unavail }
enum SwitchTwo { Ed, Vim, Emacs }
enum SwitchThree { New }
enum SwitchFour { Red, Green, Blue }

fn testSwitchOne(so: SwitchOne) -> void { }
fn testSwitchTwo(st: SwitchTwo) -> void { }
fn testSwitchThree(st: SwitchThree) -> void { }

fn testSwitchFour(e: SwitchFour) -> i32 {
    if (e == SwitchFour.Red) { return 1; }
    if (e == SwitchFour.Green) { return 2; }
    return 3;
}

fn testSwitchFourCovered(e: SwitchFour) -> i32 {
    if (e == SwitchFour.Red) { return 1; }
    if (e == SwitchFour.Green) { return 2; }
    if (e == SwitchFour.Blue) { return 3; }
    return 3;
}

fn main() -> i32 {
    var bad: i32 = 0;
    testSwitchOne(SwitchOne.Unavail);
    testSwitchTwo(SwitchTwo.Emacs);
    testSwitchThree(SwitchThree.New);
    if (testSwitchFour(SwitchFour.Red) != 1) { bad += 1; }
    if (testSwitchFour(SwitchFour.Green) != 2) { bad += 1; }
    if (testSwitchFour(SwitchFour.Blue) != 3) { bad += 1; }
    if (testSwitchFourCovered(SwitchFour.Red) != 1) { bad += 1; }
    if (testSwitchFourCovered(SwitchFour.Green) != 2) { bad += 1; }
    if (testSwitchFourCovered(SwitchFour.Blue) != 3) { bad += 1; }
    return bad;
}
