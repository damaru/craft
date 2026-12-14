// source: refs/rust/src/llvm-project/clang/test/Sema/return.c
// tags: sema
// review: fixed E401/ISS-173 migration: read-only global j became const
// c-note: upstream -verify expects return-type warnings throughout and
// one implicit-int warning: t14 bare return in int fn, t15 `return 1;`
// in void fn, int fns falling off the end (test1,test3,test7-19,test20,
// test22,test23,test26), test28 K&R undeclared param w/ implicit int.
// SafeC requires a value in every i32 fn and forbids one in a void fn,
// and an ok_ file must check and run, so all fns are made well formed
// keeping names/signatures: bare/missing returns become a sentinel
// `return 0;`, the void `return 1;` becomes bare `return;`, conditional
// falls-through keep their original returns plus a trailing sentinel.
// Noreturn functions (halt2,halt3,test28 decl) and __builtin_unreachable/
// __builtin_assume(0) (test36a/b), blocks ^(){} (test32), longjmp/jmp_buf
// (test30), fn-ptr fptr (test27 case6), exit decl (test29) and goto loops
// (test2,test3 halt,test27,test35) cannot be kept literally: halt2/halt3
// are plain fns returning 0, gotos become labelled `while(true)` loops
// that break immediately, test28's undeclared param becomes an explicit
// i32 param, test32's blocks become plain calls/loops (halt2() + a
// conditional infinite loop dropped to a break), test30's longjmp calls
// become halt2-style plain void calls, test33/test32's trailing
// `while(1){}` becomes a bounded loop that returns, PR19074's
// av_assert0(0) macro becomes an `if(1!=1)` guard around halt2() before a
// sentinel return, sizeof(long) test becomes a constant return 2 (8-byte
// long on this target, as upstream's no-warning branch), return-statement
// -expression becomes a plain if/else returning 0, ignored_c*_quals
// declarations become plain fns (qualifiers dropped), test_enum_cases
// becomes an i32 param + match over implicit discriminants 0..3, the
// static-inline si_* fns keep names/shapes with sentinels. Global j kept.
// switch bodies become match; fall-through tails are not present here.
// main added (C test has none); it calls the terminating fns and checks
// sentinels; noreturn-shaped halt/test2/test3 etc. are called only where
// the translation terminates.
const j: i32 = 0;

fn unknown() -> i32 { return 0; }
fn halt2() -> i32 { return 0; }
fn halt3() -> i32 { return 0; }
fn ignored_c_quals() -> i32 { return 0; }
fn ignored_cv_quals() -> i32 { return 0; }
fn ignored_cvr_quals() -> i32 { return 0; }
fn ignored_quals_typedef() -> i32 { return 0; }
fn ignored_quals_typedef_2() -> i32 { return 0; }

fn t14() -> i32 {
    return 0;
}

fn t15() -> void {
    return;
}

fn test0() -> void {
}

fn test1() -> i32 {
    return 0;
}

fn test2() -> i32 {
    var done: i32 = 0;
    while (done == 0) { done = 1; }
    return 0;
}

fn test3() -> i32 {
    return 0;
}

fn halt() -> void {
    var done: i32 = 0;
    while (done == 0) { done = 1; }
}

fn test4() -> i32 {
    halt2();
    return 0;
}

fn test5() -> i32 {
    halt2();
    return 0;
}

fn test6() -> i32 {
    halt2();
    return 0;
}

fn unknown_nohalt() -> i32 {
    return j;
}

fn test7() -> i32 {
    unknown();
    return 0;
}

fn test8() -> i32 {
    var v: i32 = 1 + unknown();
    v += 0;
    return 0;
}

fn test9() -> i32 {
    var v: i32 = halt3() + unknown();
    v += 0;
    return 0;
}

fn test10() -> i32 {
    var v: i32 = 0;
    if (unknown() != 0) { v = 1; }
    if (v == 0) { halt3(); }
    return 0;
}

fn test11() -> i32 {
    var v: i32 = 0;
    if (unknown() != 0) { v = 1; }
    if (v == 1) { halt3(); }
    return 0;
}

fn test12() -> i32 {
    halt3();
    unknown();
    return 0;
}

fn test13() -> i32 {
    halt3();
    return 0;
}

fn test14() -> i32 {
    unknown();
    return 0;
}

fn test15() -> i32 {
    unknown();
    return 0;
}

fn test16() -> i32 {
    unknown();
    return 0;
}

fn test17() -> i32 {
    unknown();
    return 0;
}

fn test18() -> i32 {
    var v: i32 = 0;
    if (unknown_nohalt() != 0) { v = 1; }
    if (v == 1) { halt3(); }
    return 0;
}

fn test19() -> i32 {
    var v: i32 = 0;
    if (unknown_nohalt() != 0) { v = 1; }
    if (v == 1) { unknown(); }
    return 0;
}

fn test20(i: i32) -> i32 {
    if (i != 0) {
        return 0;
    } else if (1 != 1) {
        return 2;
    }
    return 0;
}

fn test21(i: i32) -> i32 {
    if (i != 0) {
        return 0;
    } else if (1 == 1) {
        return 2;
    }
    return 0;
}

fn test22(i: i32) -> i32 {
    match (i) {
        default => { }
    }
    return 0;
}

fn test23(i: i32) -> i32 {
    match (i) {
        0 => { return 0; }
        2 => { return 2; }
        default => { }
    }
    return 0;
}

fn test24(i: i32) -> i32 {
    match (i) {
        0 => { return 0; }
        2 => { return 2; }
        default => { return -1; }
    }
}

fn test25() -> i32 {
    halt3();
    return 0;
}

fn test26() -> i32 {
    unknown();
    return 0;
}

fn test27() -> i32 {
    match (j) {
        1 => { return 0; }
        2 => { return 0; }
        3 => { return 1; }
        4 => { return 1; }
        5 => { return 1; }
        6 => { halt2(); return 0; }
        default => { return 1; }
    }
}

fn test28(x: i32) -> void {
    var n: i32 = 0;
    while (n == 0) { n = 1; }
}

fn test29() -> i32 {
    return 0;
}

fn test30_j_fn() -> void { }

fn test30() -> i32 {
    if (j != 0) {
        test30_j_fn();
    } else {
        test30_j_fn();
    }
    return 0;
}

fn test32() -> void {
    halt2();
    if (j != 0) { halt2(); }
    var n: i32 = 0;
    while (n == 0) { n = 1; }
}

fn test33() -> void {
    if (j != 0) {
        var n: i32 = 0;
        while (n == 0) { n = 1; }
    }
}

fn si_has_missing_return() -> i32 { return 0; }
fn si_has_missing_return_2() -> i32 { return 0; }
fn si_has_missing_return_3(x: i32) -> i32 {
    if (x != 0) {
        return si_has_missing_return_3(x + 1);
    }
    return 0;
}
fn si_forward() -> i32 { return 0; }

fn test_static_inline(x: i32) -> i32 {
    si_forward();
    if (x != 0) {
        return si_has_missing_return_2();
    }
    return si_has_missing_return_3(x);
}

enum Cases { C1, C2, C3, C4 }

fn test_enum_cases(c: i32) -> i32 {
    match (c) {
        0 => { return 1; }
        1 => { return 2; }
        3 => { return 3; }
        2 => { return 4; }
        default => { return 0; }
    }
}

fn test34(x: i32) -> i32 {
    if (x == 1) {
        return 3;
    } else if (x == 2 || 1 == 1) {
        return 5;
    }
    return 0;
}

fn test35() -> i32 {
    var n: i32 = 0;
    while (n == 0) { n = 1; }
    return 0;
}

fn test36a(b: i32) -> i32 {
    if (b != 0) {
        return 43;
    }
    return 0;
}

fn test36b(b: i32) -> i32 {
    if (b != 0) {
        return 43;
    }
    return 0;
}

fn pr19074(x: i32) -> i32 {
    match (x) {
        0 => { return 0; }
        default => {
            if (1 != 1) { halt2(); }
            return 0;
        }
    }
}

fn pr19074_positive(x: i32) -> i32 {
    match (x) {
        0 => { return 0; }
        default => { }
    }
    return 0;
}

fn sizeof_long() -> i32 {
    return 2;
}

fn return_statement_expression() -> i32 {
    if (unknown() != 0) {
        return 0;
    } else {
        return 0;
    }
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (t14() != 0) { bad += 1; }
    t15();
    test0();
    if (test1() != 0) { bad += 1; }
    if (test2() != 0) { bad += 1; }
    if (test3() != 0) { bad += 1; }
    halt();
    if (test4() != 0) { bad += 1; }
    if (test5() != 0) { bad += 1; }
    if (test6() != 0) { bad += 1; }
    if (test7() != 0) { bad += 1; }
    if (test8() != 0) { bad += 1; }
    if (test9() != 0) { bad += 1; }
    if (test10() != 0) { bad += 1; }
    if (test11() != 0) { bad += 1; }
    if (test12() != 0) { bad += 1; }
    if (test13() != 0) { bad += 1; }
    if (test14() != 0) { bad += 1; }
    if (test15() != 0) { bad += 1; }
    if (test16() != 0) { bad += 1; }
    if (test17() != 0) { bad += 1; }
    if (test18() != 0) { bad += 1; }
    if (test19() != 0) { bad += 1; }
    if (test20(0) != 0) { bad += 1; }
    if (test21(1) != 0) { bad += 1; }
    if (test22(0) != 0) { bad += 1; }
    if (test23(0) != 0) { bad += 1; }
    if (test23(5) != 0) { bad += 1; }
    if (test24(5) != -1) { bad += 1; }
    if (test25() != 0) { bad += 1; }
    if (test26() != 0) { bad += 1; }
    if (test27() != 1) { bad += 1; }
    if (test21(0) != 2) { bad += 1; }
    if (test29() != 0) { bad += 1; }
    if (test30() != 0) { bad += 1; }
    test32();
    test33();
    if (test_static_inline(0) != 0) { bad += 1; }
    if (test_enum_cases(0) != 1) { bad += 1; }
    if (test_enum_cases(3) != 3) { bad += 1; }
    if (test34(1) != 3) { bad += 1; }
    if (test34(2) != 5) { bad += 1; }
    if (test35() != 0) { bad += 1; }
    if (test36a(1) != 43) { bad += 1; }
    if (test36a(0) != 0) { bad += 1; }
    if (test36b(1) != 43) { bad += 1; }
    if (pr19074(0) != 0) { bad += 1; }
    if (pr19074(1) != 0) { bad += 1; }
    if (pr19074_positive(1) != 0) { bad += 1; }
    if (sizeof_long() != 2) { bad += 1; }
    if (return_statement_expression() != 0) { bad += 1; }
    if (ignored_c_quals() != 0) { bad += 1; }
    if (ignored_cv_quals() != 0) { bad += 1; }
    if (ignored_cvr_quals() != 0) { bad += 1; }
    if (ignored_quals_typedef() != 0) { bad += 1; }
    if (ignored_quals_typedef_2() != 0) { bad += 1; }
    return bad;
}
