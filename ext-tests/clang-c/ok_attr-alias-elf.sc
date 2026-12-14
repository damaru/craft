// source: refs/rust/src/llvm-project/clang/test/Sema/attr-alias-elf.c
// tags: sema
// review: fixed E401 migration: 4 read-only globals `b1`, `a1`, `test5_bar`, ... (+1 more) became const
// c-note: upstream expects errors for aliases to undefined/declared-only/
// typedef targets, alias cycles, aliasing a variable with a function and
// vice versa, and warnings for alias/aliasee type mismatches and for
// weak/section aliases; all error/warning cases are dropped for ok_ (an
// ok_ test must check clean) keeping only well-formed alias pairs.
// SafeC has no alias attribute, so each alias becomes a plain function
// forwarding to its aliasee (or, for the variable alias a1/b1, plain i32
// globals where a1 is set from b1), preserving observable behaviour for
// the valid chains (alias-to-alias forwards through the intermediate).
// The ifunc test8 case becomes a plain function returning its resolver's
// behaviour as a value holder (an fn returning i32), the variable/function
// mismatch cases (test6/test7/test8_alias) and the undefined-target cases
// (f2/f3/a2/a3/a4/test14_alias) are dropped, and the cycle f10/g10/h10 is
// dropped (a forwarding cycle cannot exist as plain functions). main is
// added for run mode (the C test is -fsyntax-only with no main).
fn g1() -> void {
}

fn f1() -> void {
    g1();
}

fn g4() -> void {
}

fn f4() -> void {
    g4();
}

fn h4() -> void {
    f4();
}

fn g5() -> void {
}

fn f5() -> void {
    g5();
}

fn h5() -> void {
    f5();
}

fn g6() -> void {
}

fn f6() -> void {
    g6();
}

fn h6() -> void {
    f6();
}

fn g7() -> void {
}

fn f7() -> void {
    g7();
}

fn h7() -> void {
    f7();
}

fn g8() -> void {
}

fn f8() -> void {
    g8();
}

fn h8() -> void {
    f8();
}

fn g9() -> void {
}

fn f9() -> void {
    g9();
}

fn h9() -> void {
    f9();
}

const b1: i32 = 42;
const a1: i32 = 42;

fn test2_bar() -> void {
}

fn test2_foo() -> void {
    test2_bar();
}

fn test2_zed() -> void {
    test2_foo();
}

fn test3_bar() -> void {
}

fn test3_foo() -> void {
    test3_bar();
}

fn test4_bar() -> void {
}

fn test4_foo() -> void {
    test4_bar();
}

const test5_bar: i32 = 0;

const test6: i32 = 0;

fn test8_ifunc() -> i32 {
    return 0;
}

fn test8() -> i32 {
    return test8_ifunc();
}

fn test9() -> void {
}

fn test9_alias() -> i32 {
    test9();
    return 0;
}

fn test10(x: i32, y: i32) -> i32 {
    return x + y;
}

fn test10_alias(x: i32, y: i32) -> i32 {
    return test10(x, y);
}

fn test11() -> i32 {
    return 7;
}

fn test11_alias(x: i32) -> i32 {
    return test11() + x;
}

fn test12(x: i32, y: i32) -> i32 {
    return x + y;
}

fn test12_alias(x: i32) -> i32 {
    return test12(x, x);
}

type IntAlias = i32;
fn test13(x: IntAlias) -> IntAlias {
    return x;
}

fn test13_alias(x: IntAlias) -> i32 {
    return test13(x);
}

fn test15() -> i32 {
    return 9;
}

fn test15_alias(x: i32) -> i32 {
    return test15() + x;
}

fn test16(x: i32) -> void {
    var t: i32 = x;
    t = t;
}

fn test16_alias() -> void {
    test16(0);
}

fn main() -> i32 {
    var bad: i32 = 0;
    f1();
    h4();
    h5();
    h6();
    h7();
    h8();
    h9();
    test2_zed();
    test3_foo();
    test4_foo();
    if (a1 != 42) { bad += 1; }
    if (test10_alias(1, 2) != 3) { bad += 1; }
    if (test11_alias(3) != 10) { bad += 1; }
    if (test12_alias(4) != 8) { bad += 1; }
    if (test13_alias(5) != 5) { bad += 1; }
    if (test15_alias(1) != 10) { bad += 1; }
    if (test8() != 0) { bad += 1; }
    test16_alias();
    test9_alias();
    return bad;
}
