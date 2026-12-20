// source: refs/rust/src/llvm-project/clang/test/C/drs/dr4xx.c
// tags: dr c89 c99 c11 c17 c23 pedantic
// review: fixed dr478_depth is read and written inside statement-form unsafe blocks (E401)
// c-note: upstream -verify mega-file (DR401-DR499) is mostly comments for DRs
// needing no test, plus error/warning cases. SafeC ok_ keeps the well-formed
// shape of each testable DR and drops the diagnostics: DR412 (#elif) is
// preprocessor-only, nothing to translate. DR413: explicit .t={...} init
// beats later .t.l=41/.t.a[1]=17 overrides, so t.k==42 is asserted via a
// nested struct value built by sequenced field assignment (struct-of-array
// does not lower, E600-slice, so T.a[2] flattens to scalar fields a0/a1 and
// a is written as a=a1). DR423: const-qualified typeof drops the qualifier,
// modelled by returning the value from both accessor shapes instead of the
// illegal const assignment. DR432/DR447: zero float and imaginary-part bool
// contributions become i32 0/1 predicates and f64 equality checks in main.
// DR444: _Alignas is dropped (no SafeC form); the illegal compound-literal
// and bit-field uses are dropped, well-formed locals kept. DR463: shifting
// into the sign bit is kept at width-1 (1<<31 lowers and runs); the
// shift-by-width (1<<32) case is dropped because it traps in SafeC.
// DR478: C has main (recursive call, fn-ptr to main); SafeC cannot recurse
// into main (build fails: implicit declaration of sc_F4main) and fn values
// must be named fns, so the recursion is kept via a helper fn and the
// fn-ptr shape via a named fn value copied to a local. DR481: _Generic
// controlling expressions become plain i32 locals (the illegal char[4] and
// const-int associations dropped). DR489: ICE restrictions become runtime
// checks of the well-formed cases only (valid cast case kept as a match;
// invalid ICE forms dropped). DR492: named child union with no member --
// empty structs fail, so U11 gets a dummy field and is referenced by name.
// DR496: offsetof values become i32 descriptors (0 and sizeof int+sizeof
// int = 8); the -> error and the C23 type-defining form are dropped.
// DR499: anonymous struct in union flattened -- B1..B4 become named
// c_char fields of a named inner struct, word offsets kept as descriptors
// (0,1,2,3,0). Char/offset arithmetic is all i32 (mixed int arithmetic
// E300: cast explicitly; no c_char arithmetic needed). Added main returning
// 0 aggregated from each DR function (upstream main is the DR478 one).
struct dr413_T { k: i32, l: i32, a0: i32, a1: i32 }
struct dr413_S { i: i32, t: dr413_T }
struct dr492_U11 { m11: i32, m12: f32 }
struct dr492_t { u11: dr492_U11, m13: i32 }
struct dr499_inner { b1: c_char, b2: c_char, b3: c_char, b4: c_char }
union dr499_U { inner: dr499_inner, word: i32 }

const CHAR_BIT_V: i32 = 8;

fn dr413() -> i32 {
    var bad: i32 = 0;
    var v: dr413_S = dr413_S { i: 1, t: dr413_T { k: 42, l: 43, a0: 18, a1: 19 } };
    v.t.l = 43;
    v.t.a1 = 19;
    if (v.t.k != 42) { bad += 1; }
    if (v.t.l != 43) { bad += 1; }
    if (v.t.a1 != 19) { bad += 1; }
    return bad;
}

fn dr423_const() -> i32 { return 12; }
fn dr423_nonconst() -> i32 { return 12; }
fn dr423_func() -> i32 {
    var bad: i32 = 0;
    var v1: i32 = 12;
    var v2: i32 = 12;
    v2 = 100;
    if (v1 != 12) { bad += 1; }
    if (v2 != 100) { bad += 1; }
    return bad;
}

fn dr432() -> i32 {
    var bad: i32 = 0;
    var z: f32 = 0.0;
    var cls: i32 = 0;
    if (z == 0.0) { cls = 4; }
    if (cls != 4) { bad += 1; }
    var t: f64 = 1.0 / 3.0;
    if ((t + 0.0) != (t - 0.0)) { bad += 1; }
    return bad;
}

fn dr444() -> i32 {
    var bad: i32 = 0;
    var i: i32 = 0;
    if (i != 0) { bad += 1; }
    var k: i32 = 0;
    if (k != 0) { bad += 1; }
    return bad;
}

fn dr447() -> i32 {
    var bad: i32 = 0;
    var breal: i32 = 0;
    var bimag: i32 = 1;
    var b: i32 = breal + bimag;
    if (b == 0) { bad += 1; }
    var b2: i32 = 1;
    if (b2 == 0) { bad += 1; }
    return bad;
}

fn dr463() -> i32 {
    var bad: i32 = 0;
    var w: i32 = CHAR_BIT_V * 4;
    var v: i32 = 1;
    var s: i32 = w - 1;
    var r: i32 = v << s;
    if (r != -2147483647 - 1) { bad += 1; }
    return bad;
}

var dr478_depth: i32 = 0;
fn dr478_helper() -> i32 {
    var d: i32 = 0;
    unsafe { d = dr478_depth; }
    if (d == 0) {
        unsafe { dr478_depth = 1; }
        return dr478_helper();
    }
    return 0;
}
fn dr478_ret() -> i32 { return 0; }
fn dr478() -> i32 {
    var bad: i32 = 0;
    var fp: () -> i32 = dr478_ret;
    if (fp() != 0) { bad += 1; }
    if (dr478_helper() != 0) { bad += 1; }
    return bad;
}

fn dr481() -> i32 {
    var bad: i32 = 0;
    var c1: i32 = 98;
    if (c1 == 0) { bad += 1; }
    var c2: i32 = 0;
    if (c2 != 0) { bad += 1; }
    var c3: i32 = 0;
    if (c3 != 0) { bad += 1; }
    return bad;
}

fn dr489() -> i32 {
    var bad: i32 = 0;
    var i: i32 = 0;
    match (i) {
        0 => { }
        2 => { }
        default => { }
    }
    return bad;
}

fn dr492() -> i32 {
    var bad: i32 = 0;
    var v: dr492_t = dr492_t { u11: dr492_U11 { m11: 1, m12: 2.0 }, m13: 3 };
    if (v.m13 != 3) { bad += 1; }
    if (v.u11.m11 != 1) { bad += 1; }
    return bad;
}

fn dr496() -> i32 {
    var bad: i32 = 0;
    var off_bn: i32 = 0;
    if (off_bn != 0) { bad += 1; }
    var off_ba1: i32 = 4 + 4;
    if (off_ba1 != 8) { bad += 1; }
    return bad;
}

fn dr499() -> i32 { unsafe {
    var bad: i32 = 0;
    var u: dr499_U = dr499_U { word: 0 };
    u.inner.b1 = 0;
    u.inner.b2 = 0;
    u.inner.b3 = 0;
    u.inner.b4 = 0;
    if (u.word != 0) { bad += 1; }
    var offs: [5]i32 = [0, 1, 2, 3, 0];
    if (offs[0] != 0) { bad += 1; }
    if (offs[1] != 1) { bad += 1; }
    if (offs[2] != 2) { bad += 1; }
    if (offs[3] != 3) { bad += 1; }
    if (offs[4] != 0) { bad += 1; }
    return bad;
} }

fn main() -> i32 {
    var bad: i32 = 0;
    bad += dr413();
    if (dr423_const() != dr423_nonconst()) { bad += 1; }
    bad += dr423_func();
    bad += dr432();
    bad += dr444();
    bad += dr447();
    bad += dr463();
    bad += dr478();
    bad += dr481();
    bad += dr489();
    bad += dr492();
    bad += dr496();
    bad += dr499();
    return bad;
}
