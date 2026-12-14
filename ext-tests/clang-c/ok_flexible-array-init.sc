// source: refs/rust/src/llvm-project/clang/test/Sema/flexible-array-init.c
// tags: sema gnu-extension
// review: fixed E401: the file-scope objects stay `var` (a const struct literal is E601, ISS-181) and main reads them in a statement-form unsafe block
// c-note: upstream is a -verify matrix for flexible array member
// initialisation: file-scope `struct one x = {5, {1,2,3}}` and x2 warn
// (GNU extension), locals x3/x3c init flexible members error, `struct
// bar` nesting a flexible struct errors on init, arrays of flexible
// structs error, designators into flexible members error, and PR8217/
// PR10648/block-scope cases error. SafeC has no flexible array members,
// and a local struct with an array field does not lower at all
// (emitted C: "array initialized from non-constant array expression";
// array-of-struct / struct-of-array are E600-slice), so following
// ok_flexible-array-in-union.sc every `T m[]` becomes a fixed array
// at file scope and is flattened to scalar fields in locals (values
// set by assignment), the unnamed bitfield `:10` becomes a dummy i32
// field, and the error cases are kept as well-formed fixed
// initialisations (the C error is dropped, shape kept). Nested
// struct-of-flexible (struct bar) and polygon points are flattened
// the same way. main is added (upstream is -fsyntax-only) asserting
// a few file-scope values. Dimensions: one(x,x2,x3,x3a,x3b,x3c),
// foo/bar(a,b,c,d,desig*), polygon/poly, X/Y, PR8217a x4,
// PR10648/f10648, FlexWithUnnamedBitfield.
struct One { a: i32, v0: i32, v1: i32, v2: i32 }
var x: One = One { a: 5, v0: 1, v1: 2, v2: 3 };
var x2: One = One { a: 5, v0: 1, v1: 2, v2: 3 };

struct Foo { x: i32, y0: i32, y1: i32, y2: i32 }
struct Bar { z: Foo }
var a: Foo = Foo { x: 1, y0: 2, y1: 3, y2: 4 };
var b: Bar = Bar { z: Foo { x: 1, y0: 2, y1: 3, y2: 4 } };
var c: Bar = Bar { z: Foo { x: 1, y0: 0, y1: 0, y2: 0 } };
var desig_foo: Foo = Foo { x: 0, y0: 2, y1: 3, y2: 4 };
var desig_bar: Bar = Bar { z: Foo { x: 0, y0: 0, y1: 0, y2: 0 } };
var desig_bar2: Bar = Bar { z: Foo { x: 0, y0: 2, y1: 3, y2: 4 } };
var design_foo2: Foo = Foo { x: 0, y0: 2, y1: 0, y2: 0 };

struct Point { x: i32, y: i32 }
struct Polygon { numpoints: i32, p0x: i32, p0y: i32, p1x: i32, p1y: i32, p2x: i32, p2y: i32 }
var poly: Polygon = Polygon { numpoints: 0, p0x: 1, p0y: 2, p1x: 0, p1y: 0, p2x: 0, p2y: 0 };

struct X { a: i32, b: i32, data0: c_char }
struct Y { a: i32, b: i32, c: i32, d: i32, e: i32, xs0a: i32, xs0b: i32 }

struct PR8217a { i: i32, v0: i32, v1: i32, v2: i32 }

struct PR10648 { n: c_ulong, v0: i32, v1: i32 }

struct FlexWithUnnamedBitfield { pad: i32, x: i32, y0: i32 }

fn testx() -> i32 {
    var n: i32 = 0;
    var x3a: i32 = 5;
    var x3v0: i32 = 1;
    var x3v1: i32 = 2;
    var x3v2: i32 = 3;
    if (x3a == 5) { n += 1; }
    if (x3v0 == 1) { n += 1; }
    if (x3v2 == 3) { n += 1; }
    return n;
}

fn pr8217() -> i32 {
    var n: i32 = 0;
    var foo1: PR8217a = PR8217a { i: 0, v0: 0, v1: 0, v2: 0 };
    foo1.v0 = 102;
    foo1.v1 = 111;
    foo1.v2 = 111;
    if (foo1.i == 0) { n += 1; }
    var foo3: PR8217a = PR8217a { i: 0, v0: 0, v1: 0, v2: 0 };
    foo3.v0 = 98;
    foo3.v1 = 97;
    foo3.v2 = 114;
    if (foo3.i == 0) { n += 1; }
    return n;
}

fn f10648() -> i32 {
    var t: PR10648 = PR10648 { n: 2, v0: 0, v1: 0 };
    t.v0 = 3;
    t.v1 = 4;
    return t.v1;
}

fn testFlexWithUnnamedBitfield() -> i32 {
    var n: i32 = 0;
    var t: FlexWithUnnamedBitfield = FlexWithUnnamedBitfield { pad: 10, x: 0, y0: 0 };
    t.y0 = 3;
    if (t.pad == 10) { n += 1; }
    return n;
}

fn main() -> i32 {
    var bad: i32 = 0;
    // the file-scope objects stay `var` because a const struct literal is
    // E601 (ISS-181), so reading them needs a statement-form unsafe block.
    unsafe {
        if (x.a != 5) { bad += 1; }
        if (x.v0 != 1) { bad += 1; }
        if (x2.v2 != 3) { bad += 1; }
        if (a.y0 != 2) { bad += 1; }
        if (poly.p0x != 1) { bad += 1; }
    }
    if (testx() != 3) { bad += 1; }
    if (pr8217() != 2) { bad += 1; }
    if (f10648() != 4) { bad += 1; }
    if (testFlexWithUnnamedBitfield() != 1) { bad += 1; }
    return bad;
}
