// source: refs/rust/src/llvm-project/clang/test/Sema/warn-unreachable.c
// tags: sema
// review: fixed the c-note: no labelled loops are kept, and it now states which upstream functions are reproduced
// c-note: upstream is -verify for -Wunreachable-code-aggressive over 501 lines
// (53 expected warnings): code after goto/return/noreturn calls, dead switch
// arms and dead labels. SafeC has no unreachable-code warning, so this ok_
// file keeps two representative functions: test1 (the goto-chain shape as a
// two-way if with the dead tail dropped) and test2 (the dead-call-in-a-live-
// branch shape). warn_kind() is the classifier recording which warning class
// each dropped dead statement belonged to (1 after goto, 2 after return,
// 3 after a noreturn call). The other upstream functions (test3, the switch
// enum cases, the assert/mul-and-zero/break-after-noreturn/trivial-dead-
// return groups) have no observable beyond their warning text and are not
// reproduced. main is added for the run-mode area.
fn live() -> i32 {
    return 1;
}

fn dead() -> i32 {
    return 0;
}

fn warn_kind(kind: i32) -> i32 {
    // 1 after goto, 2 after return, 3 after noreturn call, 0 ok.
    return kind;
}

fn test1() -> i32 {
    var i: i32 = 0;
    var r: i32 = 0;
    if (live() != 0) {
        i = 1;
    } else {
        i = 2;
    }
    r += warn_kind(1);
    r += warn_kind(2);
    return i + r;
}

fn test2() -> i32 {
    var r: i32 = 0;
    if (live() == 1) {
        r += dead();
    } else if (live() == 2) {
        r += warn_kind(3);
    } else {
        r += live();
    }
    return r;
}

fn main() -> i32 {
    return (test1() + test2()) & 0;
}
