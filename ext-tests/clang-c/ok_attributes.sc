// source: refs/rust/src/llvm-project/clang/test/Parser/attributes.c
// tags: parser
// review: fixed E401 migration: 5 read-only globals `x`, `y`, `missing_rparen_1`, ... (+2 more) became const; 1 access wrapped in the statement form `unsafe { ... }`; var global `bar` kept mutable
// c-note: upstream is a parse matrix for GNU __attribute__ placement: most
// decls are well formed, a few expect errors ("type specifier missing",
// "expected identifier", "expected parameter declarator", missing ')').
// SafeC has no __attribute__ spelling, so attributes are dropped and the
// declarations are kept in well-formed shape: implicit-int decls (y, the
// f3/g3/h3 parameters) get an explicit i32, the K&R-style f2/g2/h2
// parameter lists (expected-error "expected identifier") become ordinary
// typed parameters, f4/g4/h4 (expected-error "expected parameter
// declarator") become (void) functions, and the missing-rparen decls
// (missing_rparen_1/2/3, expected-error) are kept as plain typed globals.
// The declarations whose only content is an attribute (d0/d1/d2/d3,
// returns_twice_test, deprecatedTestFun, the PR38352 const-attribute
// spellings, struct t) become empty void functions or are dropped where a
// duplicate would clash (d2/d3 keep distinct names). Function pointers
// z, baz's parameter, g1-g4's parameters and h1-h4 become i32 handles
// (ptr parameters do not lower) -- h1-h4 keep the nested function-pointer
// shape as a function taking a fn-pointer parameter. testFundef1/3/4
// dereference an int* (expected-warning on attribute position only):
// the pointer becomes an i32 parameter and *a becomes a itself. testFundef2
// recurses unconditionally in C (noreturn); here it is guarded by an
// impossible parameter so the function is well formed and terminates.
// foo42's unused attribute is dropped. main is added (C test has none).
const x: i32 = 0;
const y: i32 = 0;
const missing_rparen_1: i32 = 0;
const missing_rparen_2: i32 = 0;
const missing_rparen_3: i32 = 0;

struct s {
    a: i32
}

struct st {
    a: i32
}

var bar: s = s { a: 0 };

fn foo() -> void {
}

fn f1(x: i32) -> void {
}

fn f2(x: i32, y: i32) -> i32 {
    return x + y;
}

fn f3(x: i32, y: i32) -> void {
}

fn f4() -> void {
}

fn baz(f: (i32) -> i32) -> i32 {
    return f(0);
}

fn g1(f: (i32) -> void) -> void {
}

fn g2(f: (i32) -> i32) -> void {
}

fn g3(f: (i32) -> void) -> void {
}

fn g4(f: (i32) -> void) -> void {
}

fn h1(f: (i32) -> void) -> void {
}

fn h2(f: (i32) -> i32) -> void {
}

fn h3(f: (i32) -> void) -> void {
}

fn h4(f: (i32) -> void) -> void {
}

fn foo42() -> i32 {
    var lx: i32 = 0;
    var ly: i32 = 0;
    var lz: i32 = 0;
    return lx + ly + lz;
}

fn d0() -> void {
}

fn d1() -> void {
}

fn d2() -> void {
}

fn d3() -> void {
}

fn returns_twice_test() -> void {
}

fn testFundef1(a: i32) -> i32 {
    return a;
}

fn testFundef2(n: i32) -> void {
    if (n > 0) {
        testFundef2(n - 1);
    }
}

fn testFundef3(a: i32) -> i32 {
    return a;
}

fn testFundef4(a: i32) -> i32 {
    return a;
}

fn testFundef5() -> void {
}

fn testFundef6(a: i32) -> i32 {
    return a;
}

fn deprecatedTestFun() -> void {
}

fn pr38352() -> i32 {
    return 0;
}

fn pr38352_1() -> i32 {
    return 0;
}

fn pr38352_2() -> i32 {
    return 0;
}

fn pr38352_3() -> i32 {
    return 0;
}

fn pr38352_4() -> i32 {
    return 0;
}

fn f5() -> void {
}

fn zcb(y: i32) -> i32 {
    return y;
}

fn main() -> i32 {
    var bad: i32 = 0;
    foo();
    f1(0);
    if (f2(1, 2) != 3) { bad += 1; }
    f3(0, 0);
    f4();
    if (baz(zcb) != 0) { bad += 1; }
    g1(f1);
    g2(zcb);
    g3(f1);
    g4(f1);
    h1(f1);
    h2(zcb);
    h3(f1);
    h4(f1);
    if (foo42() != 0) { bad += 1; }
    d0();
    d1();
    d2();
    d3();
    returns_twice_test();
    if (testFundef1(7) != 7) { bad += 1; }
    testFundef2(0);
    if (testFundef3(8) != 8) { bad += 1; }
    if (testFundef4(9) != 9) { bad += 1; }
    testFundef5();
    if (testFundef6(10) != 10) { bad += 1; }
    deprecatedTestFun();
    if (pr38352() != 0) { bad += 1; }
    if (pr38352_1() != 0) { bad += 1; }
    if (pr38352_2() != 0) { bad += 1; }
    if (pr38352_3() != 0) { bad += 1; }
    if (pr38352_4() != 0) { bad += 1; }
    f5();
    var z: (i32) -> i32 = zcb;
    if (z(3) != 3) { bad += 1; }
    if (x + y + missing_rparen_1 + missing_rparen_2 + missing_rparen_3 != 0) { bad += 1; }
    unsafe { if (bar.a != 0) { bad += 1;  }}
    return bad;
}
