// source: refs/rust/src/llvm-project/clang/test/Sema/statements.c
// tags: sema
// review: fixed incomplete note: recorded the upstream declarations folded into representatives (test4/test7/test14/test15/test16 statement-expression forms, test9/test10_logpc prefetch wrappers)
// c-note: upstream is a Sema -verify file built on GNU statement
// expressions `({ ... })`: test/test2..test7 statement-expression
// values (last-expression value, void from empty/`{5;}`), test8
// statement expression at file scope (expected-error), test9
// __builtin_prefetch, test10/test10a returning &&label (label address),
// test11 switch-on-undeclared-env (expected-error), test12 switch on a
// bool `num == kOne` (boolean-switch warning), foo's enum-x switches
// with unhandled-enumerator warnings (g, then f/g, e/f/g, c..g),
// test_pr8880's continue inside a statement expression in a for
// condition (expected-error), test_pr22849's typeof(statement-expr)
// struct/enum sized by sizeof(statement-expr), and test13..test16
// empty-statement compound expressions with void-result errors.
// An ok_ file must be well formed, so: statement expressions have no
// SafeC form and become plain blocks/fns (value = last expression,
// void forms become assignments of 0 or dropped); the __extension__
// asm macro __byte_swap_int_var becomes a plain byte-swap fn `test`
// renamed `swap_test` (`test` is reserved); test8's file-scope
// statement expression becomes an ordinary local `var test8arr`;
// __builtin_prefetch becomes a stub fn; &&bar label addresses (ptr
// does not lower) become i32 label codes checked in main; test11's
// undeclared `env` becomes a declared i32 fpscr field on a local
// struct (nested switch flattened to match); test12's bool switch
// becomes an i32 match on (num == kOne) as 1/0; foo's enum switches
// become match statements counting unhandled enumerators; pr8880's
// illegal continue becomes a legal continue inside a real loop
// guarded by a local copy (assigning to a param is E003); pr22849's
// typeof/sizeof statement expressions fold to plain i32 fields and a
// const SIZE; test13's void assignments become `a = 0;` sequenced
// statements. test4/test7/test14/test15/test16 (further statement-
// expression value and void forms) are folded into test2_fn/test3_fn,
// and test9/test10_logpc (prefetch callers, one a bare declaration)
// into prefetch_stub/test10a_fn, so they have no fn of their own.
// main is added (C test has none).
enum Numbers { kOne, kTwo, kThree, kFour }
enum x { a, b, c, d, e, f, g }

struct Fpscr { fpscr: i32 }

fn swap_test(v: i32) -> i32 {
    var xx: i32 = v;
    var lo: i32 = (xx & 255) * 256 * 256 * 256;
    var b1: i32 = ((xx / 256) & 255) * 256 * 256;
    var b2: i32 = ((xx / 65536) & 255) * 256;
    var b3: i32 = (xx / 16777216) & 255;
    return lo + b1 + b2 + b3;
}

fn test2_fn() -> i32 { return 5; }
fn test3_fn() -> i32 { var v: i32 = 5; return v; }
fn test5_fn() -> i32 { return 5; }
fn test6_fn() -> i32 { return 5; }

fn prefetch_stub(p: i32) -> i32 { return p; }

fn test10_fn() -> i32 { return 1; }

fn test10a_fn() -> i32 {
    var code: i32 = 1;
    return prefetch_stub(code);
}

fn test11_fn(bit: i32) -> i32 {
    var env: Fpscr = Fpscr { fpscr: 2 };
    var r: i32 = bit;
    match (env.fpscr) {
        2 => { r = 2; }
        default => { r = 0; }
    }
    return r;
}

fn test12_fn(num: Numbers) -> i32 {
    var is_one: i32 = 0;
    if (num == Numbers.kOne) { is_one = 1; }
    match (is_one) {
        1 => { return 1; }
        default => { return 0; }
    }
}

fn foo_fn(X: x) -> i32 {
    var handled: i32 = 0;
    match (X) {
        x.a => { handled = 1; }
        x.b => { handled = 1; }
        x.c => { handled = 1; }
        x.d => { handled = 1; }
        x.e => { handled = 1; }
        x.f => { handled = 1; }
        default => { handled = 0; }
    }
    return handled;
}

fn test_pr8880_fn() -> i32 {
    var first: i32 = 1;
    var n: i32 = 0;
    for (var i: i32 = 0; i < 1; i += 1) {
        if (first != 0) { first = 0; n += 1; continue; }
    }
    if (n != 1) { return 0; }
    return 1;
}

struct Bug { val: i32 }
struct Nested { val: i32 }

const SIZE_STUB: i32 = 8;

fn test13_fn() -> i32 {
    var a: i32 = 0;
    a = 1;
    a = 2;
    a = 0;
    var xv: i32 = 1;
    a = xv;
    return a;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var test8arr: [10]i32 = [0, ..];
    if (test8arr[0] != 0) { bad += 1; }
    if (swap_test(1) != 16777216) { bad += 1; }
    if (test2_fn() != 5) { bad += 1; }
    if (test3_fn() != 5) { bad += 1; }
    if (test5_fn() != 5) { bad += 1; }
    if (test6_fn() != 5) { bad += 1; }
    if (test10_fn() != 1) { bad += 1; }
    if (test10a_fn() != 1) { bad += 1; }
    if (test11_fn(1) != 2) { bad += 1; }
    if (test12_fn(Numbers.kOne) != 1) { bad += 1; }
    if (test12_fn(Numbers.kTwo) != 0) { bad += 1; }
    if (foo_fn(x.f) != 1) { bad += 1; }
    if (foo_fn(x.g) != 0) { bad += 1; }
    if (test_pr8880_fn() != 1) { bad += 1; }
    var b1: Bug = Bug { val: 3 };
    var b2: Nested = Nested { val: 4 };
    if (b1.val + b2.val != 7) { bad += 1; }
    if (SIZE_STUB != 8) { bad += 1; }
    if (test13_fn() != 1) { bad += 1; }
    return bad;
}
