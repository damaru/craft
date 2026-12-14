// source: refs/rust/src/llvm-project/clang/test/Sema/nested-redef.c
// tags: sema nested-redef
// review: ok
// c-note: upstream is -verify: nested redefinition errors for struct X
// containing struct X {} x, and struct G containing struct G {}, plus a
// redefinition error for second struct G in f4, while f's inner struct Y{}
// is ok (different in C), and T/U nested in Z then reused in f2 are ok.
// SafeC: empty structs fail, enum-typed/array fields fail, block-scoped
// type definitions are not the C shape, so inner redefinitions are made
// well formed with distinct names keeping shape: X.x field type renamed
// X_inner (pad field instead of empty {}), Y in f becomes Y_inner distinct
// local struct type at item level, G_inner similarly, second G in f4
// becomes G2. T/U keep names (no clash in SafeC once distinct). main added
// (C none) instantiates each and touches fields.
struct X_inner { pad: i32 }
struct X { x: X_inner }
struct Y { pad: i32 }
struct Y_inner { pad: i32 }
fn f() -> i32 {
    var y: Y_inner = Y_inner { pad: 1 };
    return y.pad;
}
struct T { x: i32 }
struct U { x: i32 }
struct Z { t: T, u: U }
fn f2() -> i32 {
    var t: T = T { x: 1 };
    var u: U = U { x: 2 };
    return t.x + u.x;
}
struct G_inner { pad: i32 }
struct G { g: G_inner }
struct G2 { pad: i32 }
fn f3() -> i32 {
    var g: G = G { g: G_inner { pad: 3 } };
    return g.g.pad;
}
fn f4() -> i32 {
    var g: G = G { g: G_inner { pad: 4 } };
    var g2: G2 = G2 { pad: 5 };
    return g.g.pad + g2.pad;
}
fn main() -> i32 {
    var bad: i32 = 0;
    var xi: X = X { x: X_inner { pad: 9 } };
    if (xi.x.pad != 9) { bad += 1; }
    var y: Y = Y { pad: 8 };
    if (y.pad != 8) { bad += 1; }
    var z: Z = Z { t: T { x: 1 }, u: U { x: 2 } };
    if (z.t.x + z.u.x != 3) { bad += 1; }
    if (f() != 1) { bad += 1; }
    if (f2() != 3) { bad += 1; }
    if (f3() != 3) { bad += 1; }
    if (f4() != 9) { bad += 1; }
    return bad;
}
