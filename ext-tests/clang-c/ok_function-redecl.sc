// source: refs/rust/src/llvm-project/clang/test/Sema/function-redecl.c
// tags: sema
// review: fixed E401: the mutated global `outer8` stays `var` and its assignment is in a statement-form unsafe block
// c-note: upstream is a -verify matrix of conflicting-redeclaration errors
// (PR3588 scope rules, K&R definitions g1/g2/isroot, static-after-extern
// g3, inner-scope f1/f2/outer1..8 conflicts, typeof/sentinel h0/h1/i0/i1,
// typedef'd fn types a/a2 with x/x2, f3's `void f3()` then `void f3(enum
// e0)`, and f4 with incomplete enum). SafeC has no K&R definitions, no
// block-scope fn declarations, no __typeof/__attribute__((sentinel)), no
// incomplete enums and no conflicting redeclarations, so every expected-
// error conflict is normalised to the single well-formed one of the
// competing declarations and signatures use the first (prototype) form:
// g0 keeps (i32,i32) and the too-many-args call becomes g0(1,2); g1's K&R
// definition becomes a prototype-form definition; g2 keeps its conflicting
// 2-param prototype as a stub; the block-scope f1/f2/f2-as-variable and
// outer1..8 inner declarations are dropped as expected-error shapes, with
// outer_test/outer_test2/outer_test3 kept as plain bodies over integer
// stubs (outer7 returns an i32 handle since int* return does not lower,
// outer6 is a stub fn declared at item level, outer8 a plain i32 variable
// so the undeclared-use fp initialiser becomes an assignment of 0); outer3,
// an empty struct in C, gets a dummy i32 field (empty structs fail) and
// outer1..5 keep (i32) prototypes as stubs; g3 drops the extern/static
// conflict and is a plain function; test/test2 keep their local i32 f1/f2
// variables only; isroot keeps the prototype form (c_short, enum e) ->
// i32 with the body comparing x == 1; `test` is a reserved word so the
// names test/test2/outer_test* become test_fn/test2_fn/outer_test_fn etc.;
// h0/h1 (variadic + sentinel: ... has no SafeC spelling) and i0/i1
// (__typeof redeclaration) become plain stub fns keeping the first
// signature; typedef int a() / a2(int*) become fn types (i32 handle for
// int*), x/x2 become stub fns and test_x calls x(5) only (the int-to-ptr
// error call x2(5) is normalised away); f3 keeps the (enum e0) definition
// only; f4 drops the incomplete enum and keeps f4() as a stub. enum e
// keeps implicit discriminants (explicit values dropped by emitter is
// moot here: e1/e2 are 0/1). main is added (upstream has none) and calls
// the kept bodies, returning 0.
enum e { e1, e2 }

enum e0 { one }

struct outer3 { dummy: i32 }

fn g0(a: i32, b: i32) -> void { }

fn g1(x: i32, y: i32) -> i32 { return x + y; }

fn g2(a: i32, b: i32) -> i32 { return 0; }

fn outer1(a: i32) -> i32 { return 0; }

fn outer2(a: i32) -> i32 { return 0; }

fn outer3_fn(a: i32) -> i32 { return 0; }

fn outer4(a: i32) -> i32 { return 0; }

var outer5: i32 = 0;

fn outer6(a: i32) -> i32 { return 0; }

fn outer7(a: i32) -> i32 { return 0; }

var outer8: i32 = 0;

fn outer_test_fn() -> i32 {
    var ip7: i32 = outer7(6);
    return ip7;
}

fn outer_test2_fn(x: i32) -> i32 {
    var ip: i32 = outer6(x);
    var ip2: i32 = outer7(x);
    return ip + ip2;
}

fn f0_fn() -> void {
    g0(1, 2);
}

fn test_fn() -> void {
    var f1: i32 = 0;
}

fn g3(a: i32) -> void { }

fn test2_fn() -> void {
    var f2: i32 = 0;
}

fn isroot(x: c_short, y: e) -> i32 {
    if (x == 1) { return 1; }
    return 0;
}

fn h0(a: c_uint) -> i32 { return 0; }

fn h1(a: c_uint) -> i32 { return 0; }

fn i0(a: c_ushort) -> void { }

fn i1(a: c_ushort) -> void { }

type a_t = () -> i32;

type a2_t = (i32) -> i32;

fn x_fn(a: i32) -> i32 { return a; }

fn x2_fn(a: i32) -> i32 { return 0; }

fn test_x_fn() -> void {
    x_fn(5);
}

fn f3(v: e0) -> void { }

fn f4() -> void { }

fn main() -> i32 {
    f0_fn();
    var r: i32 = g1(1, 2);
    r += g2(1, 2);
    test_fn();
    test2_fn();
    r += outer_test_fn();
    r += outer_test2_fn(0);
    // outer8 is a mutated global, so the write needs unsafe (E401).
    unsafe { outer8 = 0; }
    if (isroot(1, e.e1) == 1) { r += 1; }
    h0(0);
    h1(0);
    i0(0);
    i1(0);
    test_x_fn();
    f3(e0.one);
    f4();
    return 0;
}
