// source: refs/rust/src/llvm-project/clang/test/Sema/missing-field-initializers.c
// tags: sema
// review: fixed the item-level aggregate vars became locals of main (item const aggregate is ISS-181, var global needs unsafe at every read)
// c-note: upstream -verify -Wmissing-field-initializers: file-scope
// aggregate initialisers that omit a field warn (foo0={1}, bar0/bar1
// elements, data elements, noNamedImplicit), designated / empty / full
// initialisers do not, and struct S with a flexible array member no
// longer warns for the flexible field. SafeC has no flexible array
// members (f1=[] becomes a fixed v0 field), anonymous union members get
// a named field both, unnamed bitfields become a dummy pad field, the
// array-of-struct globals are flattened to scalar globals (array of
// struct does not lower), and every partial initialiser is written in
// full with a 0 for the omitted field so the file is well formed (the
// warnings disappear with the explicit zeros -- that is the point: the
// shape is kept, the missing-field diagnostic cannot be reproduced).
// main is added for run mode (upstream is -fsyntax-only) asserting the
// values, including the zero-filled omitted fields, t0/t1 union choice,
// and s.f1. The item-level aggregate vars became locals of main: an
// item-level `const` aggregate is E601 (ISS-181) and a `var` global needs
// `unsafe` at every read, so the values live where they are read.
struct Foo { a: i32, b: i32 }

struct One { a: i32, b: i32 }
struct Two { c: f32, d: f32, e: f32 }
union Three_both { one: One, two: Two }
struct Three { both: Three_both }

struct noNamedImplicit { pad0: i32, a: i32, pad1: i32, b: i32, pad2: i32 }

struct S { f0: i32, v0: i32, v1: i32 }

fn main() -> i32 { unsafe {
    var foo0: Foo = Foo { a: 1, b: 0 };
    var foo1: Foo = Foo { a: 1, b: 0 };
    var foo2: Foo = Foo { a: 0, b: 1 };
    var bar0_0: Foo = Foo { a: 1, b: 2 };
    var bar0_1: Foo = Foo { a: 1, b: 0 };
    var bar0_2: Foo = Foo { a: 1, b: 2 };
    var bar1_0a: i32 = 1;
    var bar1_0b: i32 = 2;
    var bar1_1a: i32 = 1;
    var bar1_1b: i32 = 2;
    var bar1_2a: i32 = 1;
    var bar1_2b: i32 = 0;
    var bar2_0: Foo = Foo { a: 0, b: 0 };
    var bar2_1: Foo = Foo { a: 0, b: 0 };
    var bar2_2: Foo = Foo { a: 0, b: 0 };
    var t0: Three = Three { both: Three_both { one: One { a: 1, b: 2 } } };
    var t1: Three = Three { both: Three_both { two: Two { c: 1.0, d: 2.0, e: 3.0 } } };
    var data0: Three = Three { both: Three_both { one: One { a: 1, b: 2 } } };
    var data1: Three = Three { both: Three_both { one: One { a: 1, b: 0 } } };
    var data2: Three = Three { both: Three_both { two: Two { c: 1.0, d: 2.0, e: 3.0 } } };
    var data3: Three = Three { both: Three_both { two: Two { c: 1.0, d: 2.0, e: 0.0 } } };
    var nn_0: noNamedImplicit = noNamedImplicit { pad0: 0, a: 1, pad1: 0, b: 2, pad2: 0 };
    var nn_1: noNamedImplicit = noNamedImplicit { pad0: 0, a: 1, pad1: 0, b: 0, pad2: 0 };
    var s_val: S = S { f0: 1, v0: 1, v1: 2 };
    var bad: i32 = 0;
    if (foo0.a != 1) { bad += 1; }
    if (foo0.b != 0) { bad += 1; }
    if (foo1.a != 1) { bad += 1; }
    if (foo2.b != 1) { bad += 1; }
    if (bar0_1.a != 1) { bad += 1; }
    if (bar0_1.b != 0) { bad += 1; }
    if (bar1_2a != 1) { bad += 1; }
    if (nn_0.a != 1) { bad += 1; }
    if (nn_0.b != 2) { bad += 1; }
    if (nn_1.a != 1) { bad += 1; }
    if (t0.both.one.b != 2) { bad += 1; }
    if (t1.both.two.e != 3.0) { bad += 1; }
    if (data1.both.one.b != 0) { bad += 1; }
    if (data3.both.two.e != 0.0) { bad += 1; }
    if (nn_1.b != 0) { bad += 1; }
    if (s_val.f0 != 1) { bad += 1; }
    if (s_val.v0 != 1) { bad += 1; }
    if (s_val.v1 != 2) { bad += 1; }
    return bad;
} }
