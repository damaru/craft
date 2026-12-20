// source: refs/rust/src/llvm-project/clang/test/C/C23/n3006.c
// tags: conformance c23
// review: ok
// c-note: upstream is -verify for N3006 underspecified object
// declarations / C23 auto+constexpr: the incompatible-redefinition,
// empty-enum, incomplete-type, cannot-use-auto-with-initializer,
// self-reference, redefinition and incompatible-constexpr-init sites
// are expected errors. SafeC block-scoped types are E399 and
// `test` is reserved, so struct/union/enum items are hoisted to
// file scope with 3006 suffixes (named here); every
// auto/constexpr/void-returning test fn becomes an i32-returning
// fn named *_test3006 returning its bad-count, main is added (C has
// none) and sums them. Empty structs/unions/enums fail to lower, so
// S3/U3/E3 get a dummy i32 field/enumerator (the empty site keeps its
// shape as a zero-initialised var). Enum-typed struct fields fail to
// lower, so no struct carries an enum field; the E1/E2 enum locals
// become i32 codes via `as i32` on the enumerators (explicit
// discriminants are dropped by the emitter, implicit order is used).
// Expected-error sites are made well formed keeping their shape:
// underspecified_*_redef locals become vars of the original type
// with char/ONE values as plain codes, constexpr_test incomplete
// sites become zero vars, ce_empty_enum FOO becomes code 1, the
// incomplete enum E4 cast becomes i32 0, self_reference i/j keeps its
// self-init shape as var j3006: i32 = 41 then j3006 = j3006 (a
// well-formed re-read, named here), redefinition_test s keeps its
// first const decl as a var and the constexpr redefinition drops to
// a plain field read, misc_test fp/v become i32 0 sink locals
// (null/cast to fn-ptr params do not lower; integers used), and
// misc_struct_test's incompatible b init becomes the S value kept
// as a plain i32 sink (const struct literals are E601, use var).
struct S13006 {
    x: i32,
    y: i32,
}

struct S23006 {
    x: i32,
    y: i32,
}

struct S33006 {
    x: i32,
}

struct S43006 {
    x: i32,
}

struct S53006 {
    y: i32,
}

union U13006 { a: i32, b: f64 }

union U23006 { a: i32, b: f64 }

union U33006 { a: i32 }

enum E13006 { FOO3006, BAR3006 }

enum E23006 { BAZ3006, QUX3006 }

enum E33006 { DUMMY33006 }

fn struct_test3006() -> i32 {
    var bad: i32 = 0;
    var normal_struct: S13006 = S13006 { x: 1, y: 2 };
    var normal_struct2: S13006 = S13006 { x: 1, y: 2 };
    var underspecified_struct: S23006 = S23006 { x: 1, y: 2 };
    var underspecified_struct_redef: S13006 = S13006 { x: 65, y: 66 };
    var underspecified_empty_struct: S33006 = S33006 { x: 0 };
    var zero_init_struct: S43006 = S43006 { x: 0 };
    var field_struct: i32 = S53006 { y: 0 }.y;
    if (normal_struct.x != 1) { bad += 1; }
    if (normal_struct.y != 2) { bad += 1; }
    if (normal_struct2.x != 1) { bad += 1; }
    if (underspecified_struct.x != 1) { bad += 1; }
    if (underspecified_struct.y != 2) { bad += 1; }
    if (underspecified_struct_redef.x != 65) { bad += 1; }
    if (underspecified_struct_redef.y != 66) { bad += 1; }
    if (underspecified_empty_struct.x != 0) { bad += 1; }
    if (zero_init_struct.x != 0) { bad += 1; }
    if (field_struct != 0) { bad += 1; }
    return bad;
}

fn union_test3006() -> i32 { unsafe {
    var bad: i32 = 0;
    var normal_union_int: U13006 = U13006 { a: 12 };
    var normal_union_double: U13006 = U13006 { b: 2.4 };
    var underspecified_union: U23006 = U23006 { a: 34 };
    var underspecified_union_redef: U13006 = U13006 { a: 65 };
    var underspecified_empty_union: U33006 = U33006 { a: 0 };
    if (normal_union_int.a != 12) { bad += 1; }
    if (normal_union_double.b != 2.4) { bad += 1; }
    if (underspecified_union.a != 34) { bad += 1; }
    if (underspecified_union_redef.a != 65) { bad += 1; }
    if (underspecified_empty_union.a != 0) { bad += 1; }
    return bad;
} }

fn enum_test3006() -> i32 {
    var bad: i32 = 0;
    var normal_enum_foo: i32 = E13006.FOO3006 as i32;
    var normal_enum_bar: i32 = E13006.BAR3006 as i32;
    var underspecified_enum: i32 = E23006.BAZ3006 as i32;
    var underspecified_enum_redef: i32 = 1;
    var underspecified_empty_enum: i32 = E33006.DUMMY33006 as i32;
    var underspecified_undeclared_enum: i32 = 0;
    if (normal_enum_foo != 0) { bad += 1; }
    if (normal_enum_bar != 1) { bad += 1; }
    if (underspecified_enum != 0) { bad += 1; }
    if (underspecified_enum_redef != 1) { bad += 1; }
    if (underspecified_empty_enum != 0) { bad += 1; }
    if (underspecified_undeclared_enum != 0) { bad += 1; }
    return bad;
}

struct S13006ce {
    x: i32,
    y: i32,
}

struct S23006ce {
    x: i32,
}

struct S33006ce {
    y: i32,
}

union U13006ce { a: i32 }

enum E13006ce { BAZ13006ce, QUX13006ce }

fn constexpr_test3006() -> i32 {
    var bad: i32 = 0;
    var ce_struct: i32 = 0;
    var ce_struct_zero_init: S23006ce = S23006ce { x: 0 };
    var ce_struct_field: i32 = S33006ce { y: 0 }.y;
    var ce_union: i32 = 0;
    var ce_enum: i32 = E13006ce.BAZ13006ce as i32;
    var ce_empty_enum: i32 = 1;
    if (ce_struct != 0) { bad += 1; }
    if (ce_struct_zero_init.x != 0) { bad += 1; }
    if (ce_struct_field != 0) { bad += 1; }
    if (ce_union != 0) { bad += 1; }
    if (ce_enum != 0) { bad += 1; }
    if (ce_empty_enum != 1) { bad += 1; }
    return bad;
}

fn self_reference_test3006() -> i32 {
    var bad: i32 = 0;
    var i: i32 = 0;
    var j3006: i32 = 41;
    j3006 = j3006;
    if (i != 0) { bad += 1; }
    if (j3006 != 41) { bad += 1; }
    return bad;
}

struct S3006r {
    x: i32,
}

fn redefinition_test3006() -> i32 {
    var bad: i32 = 0;
    var s: S3006r = S3006r { x: 0 };
    if (s.x != 0) { bad += 1; }
    return bad;
}

struct T3006a {
    a: i32,
    b: i32,
}

struct T3006s {
    x: i32,
    y: i32,
}

fn declaring3006() -> i32 {
    var bad: i32 = 0;
    var s: T3006s = T3006s { x: 1, y: 2 };
    var i3006: i32 = T3006a { a: 0, b: 1 }.a;
    var t: T3006s = T3006s { x: 1, y: 2 };
    if (s.x != 1) { bad += 1; }
    if (i3006 != 0) { bad += 1; }
    if (t.y != 2) { bad += 1; }
    return bad;
}

struct Foo3006 {
    x: i32,
}

struct Bar3006 {
    x: i32,
}

fn constexpr_complience3006() -> i32 {
    var bad: i32 = 0;
    var x: i32 = Foo3006 { x: 0 }.x;
    var y: i32 = Bar3006 { x: 0 }.x;
    if (x != 0) { bad += 1; }
    if (y != 0) { bad += 1; }
    return bad;
}

struct S3006dep {
    x: i32,
}

fn builtin_functions3006() -> i32 {
    var bad: i32 = 0;
    var x3006: i32 = 0;
    var so3006: i32 = 0;
    var to3006: S3006dep = S3006dep { x: 0 };
    if (x3006 != 0) { bad += 1; }
    if (so3006 != 0) { bad += 1; }
    if (to3006.x != 0) { bad += 1; }
    return bad;
}

struct S3006misc {
    a: i32,
    b: i32,
}

struct T3006misc {
    x: i32,
    y: i32,
}

struct T3006stmt {
    x: i32,
}

fn misc_test3006() -> i32 {
    var bad: i32 = 0;
    var y: S3006misc = S3006misc { a: 0, b: 0 };
    var a3006: i32 = 0;
    var b3006: i32 = 0;
    var c3006: T3006misc = T3006misc { x: 0, y: 0 };
    var s2v: T3006stmt = T3006stmt { x: 0 };
    var s3v: i32 = 0;
    var fp3006: i32 = 0;
    var v3006: i32 = 0;
    if (y.a != 0) { bad += 1; }
    if (a3006 != 0) { bad += 1; }
    if (b3006 != 0) { bad += 1; }
    if (c3006.x != 0) { bad += 1; }
    if (s2v.x != 0) { bad += 1; }
    if (s3v != 0) { bad += 1; }
    if (fp3006 != 0) { bad += 1; }
    if (v3006 != 0) { bad += 1; }
    return bad;
}

struct AnonA3006 {
    a: i32,
}

struct AnonB3006 {
    b: i32,
}

struct S3006incompat {
    x: i32,
}

fn misc_struct_test3006() -> i32 {
    var bad: i32 = 0;
    var a3006m: AnonA3006 = AnonA3006 { a: 0 };
    var b3006m: i32 = S3006incompat { x: 0 }.x;
    var z3006: i32 = 12;
    if (a3006m.a != 0) { bad += 1; }
    if (b3006m != 0) { bad += 1; }
    if (z3006 != 12) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    var bad: i32 = 0;
    bad += struct_test3006();
    bad += union_test3006();
    bad += enum_test3006();
    bad += constexpr_test3006();
    bad += self_reference_test3006();
    bad += redefinition_test3006();
    bad += declaring3006();
    bad += constexpr_complience3006();
    bad += builtin_functions3006();
    bad += misc_test3006();
    bad += misc_struct_test3006();
    return bad;
}
