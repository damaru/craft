// source: refs/rust/src/llvm-project/clang/test/Sema/attr-deprecated.c
// tags: sema
// review: fixed E401 migration: 8 read-only globals `var_dep`, `test2`, `test3`, ... (+5 more) became const; 1 access wrapped in the statement form `unsafe { ... }` (1 of them whole function bodies, where a local initialiser reads the global); var globals `test11`, `test12`, `test17`, ... (+4 more) kept mutable
// c-note: upstream is -verify with expected deprecated warnings. SafeC has
// no __attribute__((deprecated)) and no diagnostics to expect, so an ok_
// test keeps the declarations/calls well-formed and drops the attribute.
// old_fn recursion, struct foo field access (via value, not ptr deref which
// does not lower), typedef aliases as `type`, and enum Test20 are kept.
// sizeof uses are dropped (sizeof(T) does not lower); the pointer/array-size
// uses of foo_dep become the i32 width 4 (foo has one i32 field), so
// test11/test12 are [4]c_char arrays and test15/test16 are 4. Every
// declaration the attribute sat on is kept: bar_dep and the anonymous-union
// free test22 gain a scalar field (empty structs fail), test2..test5 are
// pointer globals and become i32 descriptors, test17..test19 are foo_dep
// values, test6/test7 become fn type aliases returning foo_dep, test8/test9
// return descriptors, and test10/test13/test14/test20 keep their bodies.
// Added main returning 0 (C test is -fsyntax-only, no main).
struct foo { x: i32 }
type foo_dep = foo;
type test23_ty = i32;

struct bar_dep { x: i32 }

enum Test20 {
    test20_a, test20_b,
}

struct test22 {
    a: foo,
    b: foo,
    c: foo,
    d: foo,
    e: foo,
    f: foo
}

type test6_t = (i32) -> foo;
type test7_t = (i32) -> foo;

const var_dep: i32 = 7;

const test2: i32 = 0;
const test3: i32 = 0;
const test4: i32 = 0;
const test5: i32 = 0;
var test11: [4]c_char = [0, ..];
var test12: [4]c_char = [0, ..];
const test15: c_ulong = 4;
const test16: c_ulong = 4;
var test17: foo = foo { x: 0 };
var test18: foo = foo { x: 0 };
var test19: foo = foo { x: 0 };
var test21: [1]c_char = [0, ..];
const test23_v: test23_ty = 0;

fn f() -> i32 {
    return 1;
}

fn g() -> void {
}

fn old_fn() -> i32 {
    return 1;
}

var fn_ptr: () -> i32 = old_fn;

fn a() -> i32 {
    var p: () -> i32 = f;
    var r: i32 = f();
    return r + var_dep;
}

fn w() -> i32 {
    return var_dep;
}

fn test1() -> void {
    var f1: foo = foo { x: 17 };
    var f2: foo = foo { x: 17 };
    if (f1.x != f2.x) { }
}

fn test8() -> i32 {
    var n: i32 = 0;
    return n;
}

fn test9() -> i32 {
    return 4;
}

fn test10() -> void {
    var localvar: foo = foo { x: 0 };
    if (localvar.x == 0) { }
}

fn test13(foo_desc: i32) -> i32 {
    return foo_desc;
}

fn test14(foo_desc: i32) -> i32 {
    return foo_desc;
}

fn test20() -> void {
    var tv: Test20 = Test20.test20_a;
    tv = Test20.test20_b;
    if ((tv as i32) != 1) { }
}

fn main() -> i32 {
    unsafe {
        var f1: foo = foo { x: 17 };
        f1.x += 1;
        if (f1.x != 18) { return 1; }
        if (a() != 8) { return 2; }
        if (w() != 7) { return 3; }
        var v: test23_ty = test23_v;
        if (v != 0) { return 4; }
        test1();
        test10();
        test20();
        var t22: test22 = test22 { a: f1 };
        if (t22.a.x != 18) { return 5; }
        if (test15 != 4 || test16 != 4) { return 6; }
        if (test17.x + test18.x + test19.x != 0) { return 7; }
        if (test2 + test3 + test4 + test5 != 0) { return 8; }
        if ((test11[0] as i32) != 0 || (test12[1] as i32) != 0) { return 9; }
        if ((test21[0] as i32) != 0) { return 10; }
        if (fn_ptr() != 1) { return 11; }
        if (test13(0) + test14(0) != 0) { return 12; }
        return 0;
    }
}
