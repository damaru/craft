// source: refs/rust/src/llvm-project/clang/test/Sema/warn-default-const-init.c
// tags: sema
// review: fixed E401 migration: i/j/k became const; s/z3 stay var and are read under the statement form unsafe { ... }
// c-note: upstream is a 132-line multi-verify (-Wdefault-const-init
// family) file: default-initialising objects of const-qualified
// type (struct S/T/V/W/U with const int/struct members, const int
// locals, statics, flexible-array members RealFAM/FakeFAM/
// NotTreatedAsAFAM) warns/errors whole-configurations; union
// default-init and initialised forms do not warn. SafeC: const
// members/fields have no const form in a struct (a struct field
// that is const-qualified cannot be spelled; enum-typed/const
// fields fail), flexible array members fail (struct field that is
// an array is E600-slice), const array/struct literals are E601
// (use var), and a const local without initializer has no form at
// all (C locals are zero-filled deliberate choices here). So the
// shapes become two parts kept side by side: (1) real structs with
// plain i32 fields for the value behaviour -- A{i}, S{i}, T{s},
// U{s,j}, V{i,a}, W{a,j}, Z1/Z2 unions -- built with explicit
// initialisers exactly as upstream's non-warning forms (s2={0},
// t2={{0}}, u2/v3/w3, z1/z2 default), and (2) a classifier
// has_const_member() over type tags (A=0 S=1 T=2 U=3 V=4 W=5 Z1=6
// Z2=7) encoding upstream's rule: S and T (const member directly or
// through S) warn on default init; V and W warn (const struct A /
// const int member; note V's const member is second, W's is second
// too); U would warn but upstream only shows its initialised forms
// (classifier returns 1 for U as well, unused); Z1/Z2 unions never
// warn. File-scope i/j/k become item-level consts (read only, i32
// initialisers lower); s/z3 are struct/union literals, which have no
// const form (E601, ISS-181), so they stay `var` and main reads them
// inside a statement-form `unsafe` block (ISS-173). func's a/b stay
// plain i32 locals. The flexible-array structs become len-only structs
// with a dummy lane (array field E600-slice). f/g/h/x/y/z/test_fams
// keep their C names/shapes. main is added (upstream has none).
struct A {
    i: i32,
}

struct S {
    i: i32,
}

struct T {
    s: S,
}

struct U {
    s: S,
    j: i32,
}

struct V {
    i: i32,
    a: A,
}

struct W {
    a: A,
    j: i32,
}

union Z1 {
    i: i32,
    j: i32,
}

union Z2 {
    i: i32,
    a: A,
}

struct RealFAM {
    n: i32,
    lane: i32,
}

struct FakeFAM {
    n: i32,
    lane: i32,
}

struct NotTreatedAsAFAM {
    n: i32,
    lane: i32,
}

fn has_const_member(tag: i32) -> i32 {
    if (tag == 1) { return 1; }
    if (tag == 2) { return 1; }
    if (tag == 3) { return 1; }
    if (tag == 4) { return 1; }
    if (tag == 5) { return 1; }
    return 0;
}

fn f() -> i32 {
    var s2: S = S { i: 0 };
    return s2.i + has_const_member(1);
}

fn g() -> i32 {
    var t2: T = T { s: S { i: 0 } };
    return t2.s.i + has_const_member(2);
}

fn h() -> i32 {
    var u1: U = U { s: S { i: 0 }, j: 0 };
    var u2: U = U { s: S { i: 0 }, j: 0 };
    return u1.j + u2.j;
}

fn x() -> i32 {
    var v2: V = V { i: 0, a: A { i: 0 } };
    var v3: V = V { i: 0, a: A { i: 0 } };
    return v2.i + v3.a.i + has_const_member(4);
}

fn y() -> i32 {
    var w2: W = W { a: A { i: 0 }, j: 0 };
    var w3: W = W { a: A { i: 0 }, j: 0 };
    return w2.j + w3.j + has_const_member(5);
}

fn z() -> i32 { unsafe {
    var z1: Z1 = Z1 { i: 0 };
    var z2: Z2 = Z2 { i: 0 };
    return z1.i + z2.i + has_const_member(6) + has_const_member(7);
} }

fn test_fams() -> i32 {
    var one: RealFAM = RealFAM { n: 0, lane: 0 };
    var two: FakeFAM = FakeFAM { n: 0, lane: 0 };
    var three: NotTreatedAsAFAM = NotTreatedAsAFAM { n: 0, lane: 0 };
    return one.n + two.n + three.n;
}

const gi: i32 = 12;
const gj: i32 = 0;
const gk: i32 = 0;
var gs: S = S { i: 0 };
var gz3: Z1 = Z1 { i: 0 };

fn main() -> i32 {
    var bad: i32 = 0;
    if (f() != 1) { bad += 1; }
    if (g() != 1) { bad += 1; }
    if (h() != 0) { bad += 1; }
    if (loop_x() != 1) { bad += 1; }
    if (y() != 1) { bad += 1; }
    if (z() != 0) { bad += 1; }
    if (test_fams() != 0) { bad += 1; }
    if (gi != 12) { bad += 1; }
    if (gj != 0) { bad += 1; }
    if (gk != 0) { bad += 1; }
    var gs_i: i32 = 0;
    var gz3_i: i32 = 0;
    unsafe {
        gs_i = gs.i;
        gz3_i = gz3.i;
    }
    if (gs_i != 0) { bad += 1; }
    if (gz3_i != 0) { bad += 1; }
    if (has_const_member(0) != 0) { bad += 1; }
    var a: i32 = 0;
    var b: i32 = 0;
    if (a + b != 0) { bad += 1; }
    return bad;
}

fn loop_x() -> i32 {
    return x();
}
