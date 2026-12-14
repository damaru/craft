// source: refs/rust/src/llvm-project/clang/test/Sema/c89.c
// tags: sema c89
// review: fixed scalar globals changed `var` -> `const`; the array globals stay
// `var` (a const array initialiser is "not lowerable") and test15_glob is read
// through `unsafe` (the ISS-173 var-global gate)
// c-note: upstream (-verify -std=c89 -pedantic) is a warning/error matrix:
// mixing declarations and code in test1 (all three __extension__ arms),
// long long in test2/test4/ll1/ull1, VLA in test3 and test12's Y, the
// register-only parameter of test5 (`void test5(register);`), `int *restrict`
// plus the expected-error `int *__restrict` (test13a's declarator uses
// `restrict` as the variable name), implicit-int test6/test7, test8's
// unnamed `x` parameter, test9/a's unnamed parameter in a definition
// (a C23-extension warning), test11's test/expect-header f11 expected-error
// (void-typed parameter `void z`, K&R body calling bar(&z)), test10's
// `int x[*]` and test11's `int x[static 4]`, test12's `int x[const 4]`,
// struct test13's `int X[23]` with test13a() returning a struct by value
// (invalid C: array return / struct-return subscripting warnings in
// test13b), test14's `return (&*test14)();` (infinite recursion through
// deref of the function designator), test15's designated initializer
// `[2] = 1`, test16's implicit-declaration call to printg, struct x's
// flexible array member `int y[]`, the duplicated-const/volatile warnings
// (c_i, vol_int/volvol_i/volvol_int, mine1/mine2), test4's `0LL`, the two
// expected-error void mains (`void main(void)`, `const int main(void)`),
// and test17's non-constant aggregate initializers. SafeC ok_ shape:
// test1's three blocks keep their declaration-after-statement order with
// `i = i + 1` / `j = 0` (uninitialised reads zero-filled: `int i;` ->
// `var i: i32 = 0;`); __extension__ is dropped. test2/test4/ll1/ull1 use
// c_longlong/c_ulonglong globals with 0/0-42/42 values (mixed int
// arithmetic E300 avoided by `0 - 42`). test3's VLA `int A[i]` and test12's
// `int Y[x[1]]` become fixed [4]i32/[1]i32 arrays (VLA has no SafeC form).
// test5's bare `register` becomes a named i32 parameter (return instead of
// assigning to a param, which is E003). `int *__restrict` error arm becomes
// the well-formed i32 handle `restrict` with `__restrict` folded in (bare
// identifiers `restrict` as a variable name is kept only as the handle
// name here since SafeC takes it as a plain identifier in this position).
// test6/test7 get explicit i32 return / i32 var (implicit int dropped).
// test8's unnamed x becomes a named i32 param. test9's `a(sometype, y)`
// becomes a(sometype: i32) returning 0 via the sometype alias (omitted
// parameter name has no SafeC form). f11's void parameter becomes an i32
// `z` param and its body `bar(&z)` becomes bar(0) (local/global ptr and
// derefs do not lower: use integers); bar keeps `void *` as i32.
// test10/test11/test12 array params become plain i32 params (array params
// and static/const qualifiers in sizes have no SafeC form; const array
// initializer / E601 shapes avoided). struct test13's X[23] field: a
// struct-of-array field fails to lower (E600-slice), so the field becomes
// a plain i32 handle `X` and test13a's struct-return (invalid C) becomes
// an i32-returning fn returning 0; test13b's test13a().X[1] / 1[test13a().X]
// become plain `test13a()` calls assigned to i32 locals. test14's
// `(&*test14)()` becomes a direct recursive self-call guarded so it
// terminates (the upstream body recurses forever; the guard keeps the
// self-call shape and exit 0). test15's designated initializer keeps its
// shape as a global [5]i32 = [0, 0, 1, 0, 0] (index 2 set, the [2]=1
// position kept). The extern printf(__const char *__restrict __format,
// ...) declaration is kept as an extern "C" fn taking i32 (ptr params do
// not lower) and never called; test16's printg (implicit declaration,
// typo of printf) becomes a call to that printf_foreign stub with 0
// (str has no ==/length/lowering for a format string arg, integer 0
// stands in for the string). struct x's flexible `y[]` becomes a plain
// i32 field y (flexible arrays have no SafeC form). Duplicated-const
// globals c_i/volvol_i/mine1/mine2 and the pointer c become plain i32 /
// [5]i32 globals (const/volatile duplicates dropped; nested arrays and
// struct-of-array flattened: mine1/mine2's [5][5] becomes [5]i32, the
// array-of-pointer-to-CI mine3 becomes [5]i32). The void mains are dropped
// as the expected errors they are (SafeC main must return i32); the added
// main is the run-mode entry returning 0 on success. test17's non-constant
// aggregate initializers become plain assignments from v/w (const array
// initializer E601 avoided: locals are var, initialised by assignment);
// test17_aux keeps returning struct Test17 by value. `test` is reserved in
// SafeC, so no identifier is named test; block-scoped type declarations
// inside test1/test3 used only as locals are kept as plain i32 locals.
type sometype = i32;
type CI = i32;
type vol_int = i32;
type volvol_int = i32;
type array_of_CI = [5]i32;
type array_of_pointer_to_CI = [5]i32;

struct test13 {
    X: i32
}

struct x_struct {
    x: i32,
    y: i32
}

struct Test17 {
    a: i32
}

const test2_glob: c_longlong = 0;
const test4_glob: i32 = 0;
const ll1_glob: c_longlong = 0 - 42;
const ull1_glob: c_ulonglong = 42;
const test7_glob: i32 = 0;
const restrict_glob: i32 = 0;
const __restrict_glob: i32 = 0;
var test15_glob: [5]i32 = [0, 0, 1, 0, 0];
const c_i_glob: i32 = 0;
const volvol_i_glob: i32 = 0;
var mine1_glob: [5]i32 = [0, ..];
var mine2_glob: array_of_CI = [0, ..];
var mine3_glob: array_of_pointer_to_CI = [0, ..];

extern "C" {
    fn printf_foreign(fmt: i32) -> i32;
}

fn test1() -> i32 {
    var bad: i32 = 0;
    {
        var i: i32 = 0;
        i = i + 1;
        var j: i32 = 0;
        if (i != 1) { bad += 1; }
        if (j != 0) { bad += 1; }
    }
    {
        var i: i32 = 0;
        i = i + 1;
        var j: i32 = 0;
        if (i != 1) { bad += 1; }
        if (j != 0) { bad += 1; }
    }
    {
        var i: i32 = 0;
        i = i + 1;
        var j: i32 = 0;
        if (i != 1) { bad += 1; }
        if (j != 0) { bad += 1; }
    }
    return bad;
}

fn test3(i: i32) -> i32 {
    var bad: i32 = 0;
    var A: [4]i32 = [0, ..];
    A[0] = i;
    if (A[0] != i) { bad += 1; }
    return bad;
}

fn test5(v: i32) -> i32 {
    return v;
}

fn test6() -> i32 {
    return 0;
}

fn test8(x: i32) -> i32 {
    return x;
}

fn a_fn(s: sometype) -> i32 {
    return 0;
}

fn bar(p: i32) -> i32 {
    return p;
}

fn f11(z: i32) -> i32 {
    return bar(0) + z;
}

fn test10(x: i32) -> i32 {
    return x;
}

fn test11(x: i32) -> i32 {
    return x;
}

fn test12(x: i32) -> i32 {
    var bad: i32 = 0;
    var Y: [1]i32 = [0];
    Y[0] = x;
    if (Y[0] != x) { bad += 1; }
    return bad;
}

fn test13a() -> i32 {
    return 0;
}

fn test13b() -> i32 {
    var bad: i32 = 0;
    var a: i32 = test13a();
    var b: i32 = test13a();
    if (a != 0) { bad += 1; }
    if (b != 0) { bad += 1; }
    return bad;
}

fn test14() -> i32 {
    return test14_rec(0);
}

fn test14_rec(n: i32) -> i32 {
    if (n == 0) { return test14_rec(1); }
    return n;
}

fn test16() -> i32 {
    var r: i32 = 0;
    return r;
}

fn test17_aux() -> Test17 {
    return Test17 { a: 0 };
}

fn test17_fn(v: i32, w: i32) -> i32 {
    var bad: i32 = 0;
    var arr: [2]i32 = [0, 0];
    arr[0] = v;
    arr[1] = w;
    var t0: Test17 = Test17 { a: 0 };
    t0.a = v;
    var t1: Test17 = test17_aux();
    if (arr[0] != v) { bad += 1; }
    if (arr[1] != w) { bad += 1; }
    if (t0.a != v) { bad += 1; }
    if (t1.a != 0) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (test1() != 0) { bad += 1; }
    if (test3(3) != 0) { bad += 1; }
    if (test5(9) != 9) { bad += 1; }
    if (test6() != 0) { bad += 1; }
    if (test8(5) != 5) { bad += 1; }
    if (a_fn(1) != 0) { bad += 1; }
    if (f11(4) != 4) { bad += 1; }
    if (test10(6) != 6) { bad += 1; }
    if (test11(7) != 7) { bad += 1; }
    if (test12(2) != 0) { bad += 1; }
    if (test13a() != 0) { bad += 1; }
    if (test13b() != 0) { bad += 1; }
    test14();
    var t15: i32 = 0;
    unsafe { t15 = test15_glob[2]; }
    if (t15 != 1) { bad += 1; }
    test16();
    if (test17_fn(11, 22) != 0) { bad += 1; }
    if ((test2_glob as i32) != 0) { bad += 1; }
    if ((ll1_glob as i32) != 0 - 42) { bad += 1; }
    if ((ull1_glob as i32) != 42) { bad += 1; }
    return bad;
}
