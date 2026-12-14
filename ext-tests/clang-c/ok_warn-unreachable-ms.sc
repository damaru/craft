// source: refs/rust/src/llvm-project/clang/test/Sema/warn-unreachable-ms.c
// tags: sema ms-extensions unreachable-code
// review: ok
// c-note: upstream -fms-extensions -Wunreachable-code -verify (i686-pc-win32): MS __try/__except/__leave; g1 f() after __leave warns (1) [empty try and filter-expr forms no-warn]; g2 nested try: inner f() after __leave warns + outer f() after __leave warns (=2); g3 __leave in inner except exits outer: f() after outer __leave warns (=1). SafeC has no __try/__except/__leave (MS SEH forms): each becomes if-chain/return encoding keeping shape. f() stub -> ff()->i32 returns 1 (call for shape). __leave -> marker var leave=1 + sequenced unreachable marker: `if (leave!=0){ dead+=1; }` stands for the warned never-executed f() (well-formed ok_ shape; the dead call is not executed, count returned). __except filter (1)/(2) -> except-code param. g1 returns dead-count 1 (+100 guard sums), g2=2, g3=1. Empty try/except arms kept as empty if blocks. main added (C has none) checking g1()=1,g2()=2,g3()=1.
fn ff() -> i32 { return 1; }
fn g1() -> i32 {
    var dead: i32 = 0;
    var leave: i32 = 0;
    var c0: i32 = ff();
    if (c0 == -999) { dead += 100; }
    leave = 1;
    if (leave != 0) { dead += 1; }
    if (leave == 0) { var c1: i32 = ff(); if (c1 == -999) { dead += 100; } }
    if (leave == 0) { var c2: i32 = ff(); if (c2 == -999) { dead += 100; } }
    return dead;
}
fn g2() -> i32 {
    var dead: i32 = 0;
    var leave_in: i32 = 0;
    var c0: i32 = ff();
    if (c0 == -999) { dead += 100; }
    leave_in = 1;
    if (leave_in != 0) { dead += 1; }
    var leave: i32 = 0;
    var c1: i32 = ff();
    if (c1 == -999) { dead += 100; }
    leave = 1;
    if (leave != 0) { dead += 1; }
    return dead;
}
fn g3() -> i32 {
    var dead: i32 = 0;
    var c0: i32 = ff();
    if (c0 == -999) { dead += 100; }
    var leave: i32 = 1;
    if (leave != 0) { dead += 1; }
    return dead;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (g1() != 1) { bad += 1; }
    if (g2() != 2) { bad += 1; }
    if (g3() != 1) { bad += 1; }
    return bad;
}
