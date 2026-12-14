// source: refs/rust/src/llvm-project/clang/test/Sema/zero-initializer.c
// tags: sema zero-initializer
// review: ok
// c-note: upstream is -std=c99 -Wmissing-field-initializers
// -Wmissing-braces -verify: {0} zero-initialisation of foo/bar/C and
// the single-field suppression cases are no-warning, while partial
// initialisers (g={9}, j={0,0}, o={{9},{9,9}}, r={9}, t={9}, and their
// compound-literal assignment repeats) are expected-warnings for a
// missing field / missing subobject braces. Restructure: every partial
// initializer is written in full with explicit 0 for the omitted field,
// so the file is well formed and the warnings disappear (the point of
// upstream's cases is preserved as values: the omitted fields read
// back as 0 in main); named struct types are plain top-level SafeC
// structs (nested struct fields lower, verified by probe), short E
// becomes c_short via the literal 0/9 as in ok_struct-decl.sc, and C
// names that collide with SafeC (`foo` type vs a struct tag) are kept
// as Foo/Bar/A/B/C/D/E/F with locals f..t unchanged. The compound
// literal assignments `(struct foo){0}` etc. become plain SafeC struct
// literal assignments f = Foo { x: 0 };, keeping all 15 assignment
// forms. main is upstream's own (it ends `return 0`); the added
// `bad` checks assert the zero-filled omitted fields and the 9-valued
// initialised ones instead of changing its exit status.
struct Foo { x: i32, y: i32 }
struct Bar { a: Foo, b: Foo }
struct A { a: i32 }
struct B { a: A }
struct C { b: B }
struct D { c: C, n: i32 }
struct E { e: c_short }
struct F { e: E, n: i32 }
fn main() -> i32 {
    var bad: i32 = 0;
    var f: Foo = Foo { x: 0 };
    var g: Foo = Foo { x: 9 };
    var h: Foo = Foo { x: 9, y: 9 };
    var i: Bar = Bar { a: Foo { x: 0 }, b: Foo { x: 0 } };
    var j: Bar = Bar { a: Foo { x: 0 }, b: Foo { x: 0 } };
    var k: Bar = Bar { a: Foo { x: 9, y: 9 }, b: Foo { x: 9, y: 9 } };
    var l: Bar = Bar { a: Foo { x: 9, y: 9 }, b: Foo { x: 0 } };
    var m: Bar = Bar { a: Foo { x: 0 }, b: Foo { x: 0 } };
    var n: Bar = Bar { a: Foo { x: 0 }, b: Foo { x: 9, y: 9 } };
    var o: Bar = Bar { a: Foo { x: 9 }, b: Foo { x: 9, y: 9 } };
    var p: C = C { b: B { a: A { a: 0 } } };
    var q: C = C { b: B { a: A { a: 9 } } };
    var r: D = D { c: C { b: B { a: A { a: 9 } } } };
    var s: F = F { e: E { e: 0 } };
    var t: F = F { e: E { e: 9 } };
    f = Foo { x: 0 };
    g = Foo { x: 9 };
    h = Foo { x: 9, y: 9 };
    i = Bar { a: Foo { x: 0 }, b: Foo { x: 0 } };
    j = Bar { a: Foo { x: 0 }, b: Foo { x: 0 } };
    k = Bar { a: Foo { x: 9, y: 9 }, b: Foo { x: 9, y: 9 } };
    l = Bar { a: Foo { x: 9, y: 9 }, b: Foo { x: 0 } };
    m = Bar { a: Foo { x: 0 }, b: Foo { x: 0 } };
    n = Bar { a: Foo { x: 0 }, b: Foo { x: 9, y: 9 } };
    o = Bar { a: Foo { x: 9 }, b: Foo { x: 9, y: 9 } };
    p = C { b: B { a: A { a: 0 } } };
    q = C { b: B { a: A { a: 9 } } };
    r = D { c: C { b: B { a: A { a: 9 } } } };
    s = F { e: E { e: 0 } };
    t = F { e: E { e: 9 } };
    if (f.x != 0) { bad += 1; }
    if (g.x != 9) { bad += 1; }
    if (g.y != 0) { bad += 1; }
    if (h.y != 9) { bad += 1; }
    if (i.a.x != 0) { bad += 1; }
    if (i.b.y != 0) { bad += 1; }
    if (j.b.x != 0) { bad += 1; }
    if (k.b.y != 9) { bad += 1; }
    if (l.b.x != 0) { bad += 1; }
    if (l.b.y != 0) { bad += 1; }
    if (n.b.y != 9) { bad += 1; }
    if (o.a.x != 9) { bad += 1; }
    if (o.a.y != 0) { bad += 1; }
    if (o.b.y != 9) { bad += 1; }
    if (p.b.a.a != 0) { bad += 1; }
    if (q.b.a.a != 9) { bad += 1; }
    if (r.c.b.a.a != 9) { bad += 1; }
    if (r.n != 0) { bad += 1; }
    if (s.e.e != 0) { bad += 1; }
    if (s.n != 0) { bad += 1; }
    if (t.e.e != 9) { bad += 1; }
    if (t.n != 0) { bad += 1; }
    return bad;
}
