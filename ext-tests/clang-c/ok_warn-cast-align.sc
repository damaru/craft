// source: refs/rust/src/llvm-project/clang/test/Sema/warn-cast-align.c
// tags: sema
// review: ok
// c-note: upstream is -verify (-Wcast-align, x86_64-apple-darwin10): warns
// "cast from X* to Y* increases required alignment from A to B" when the
// destination pointer alignment exceeds the source. test0: char*->char* no,
// ->short* (1->2) and ->int* (1->4) warn. test1: void* (and const volatile
// void*/const char* etc. via void*) never warns -- void* is exempt and
// non-void sources only warn through it; all 12 casts silent. test2:
// char*->struct A* with __attribute__((aligned(16))) warns 1->16. test3:
// incomplete struct B* cast does not warn (no layout/alignment known).
// test4: int* casts from aligned(4) arrays/fields (global a, s.a, s.s0)
// do not warn. test5: function-pointer cast does not warn. test6:
// int*->void** warns 4->8; its block-scoped struct also has an
// expected-error for unknown type 'doesnotexist' (upstream expects errors,
// so this ok_ file makes it well formed: the field type becomes i32 and
// the struct moves to item level -- block-scoped type is E399 -- keeping
// the void** cast and &foo.hello shape). SafeC gaps: local/global ptr and
// most derefs do not lower (use integers), alignof/sizeof do not lower,
// __attribute__((aligned)) has no spelling, const/volatile pointer
// qualifiers have no spelling, c_char casts emit an undefined helper.
// Each pointer type is an i32 tag carrying (src_align, dst_align, kind):
// kind 0 = object ptr with known alignment, 1 = void* source (exempt),
// 2 = incomplete (exempt), 3 = function ptr (exempt). warns_cast_align
// returns 1 iff kind==0 && dst>src. test0..test6 replay their casts as
// tag checks and return warning counts; aligned structs A/S0/S are kept
// as lane structs (array field -> lanes) with alignment noted in tags.
// main is added (upstream has none) and checks the counts.
fn warns_align(src_align: i32, dst_align: i32, kind: i32) -> i32 {
    if (kind == 0 && dst_align > src_align) { return 1; }
    return 0;
}

struct S_ca {
    b0: i32,
    b1: i32,
    b2: i32,
    b3: i32,
    b4: i32,
    b5: i32,
    b6: i32,
    b7: i32,
    b8: i32,
    b9: i32,
    b10: i32,
    b11: i32,
    b12: i32,
    b13: i32,
    b14: i32,
    b15: i32,
}

struct S0_ca {
    a0: i32,
    a1: i32,
    a2: i32,
    a3: i32,
    a4: i32,
    a5: i32,
    a6: i32,
    a7: i32,
    a8: i32,
    a9: i32,
    a10: i32,
    a11: i32,
    a12: i32,
    a13: i32,
    a14: i32,
    a15: i32,
}

struct S_ca2 {
    a0: i32,
    a1: i32,
    a2: i32,
    a3: i32,
    a4: i32,
    a5: i32,
    a6: i32,
    a7: i32,
    a8: i32,
    a9: i32,
    a10: i32,
    a11: i32,
    a12: i32,
    a13: i32,
    a14: i32,
    a15: i32,
}

struct Foo_ca {
    hello: i32,
    world: i32,
}

fn dummy_ca(p: i32) -> i32 { return p; }

fn test0(p: i32) -> i32 {
    var n: i32 = 0;
    if (warns_align(1, 1, 0) != 0) { n += 1; }
    if (warns_align(1, 2, 0) != 0) { n += 1; }
    if (warns_align(1, 4, 0) != 0) { n += 1; }
    return n + dummy_ca(p);
}

fn test1(p: i32) -> i32 {
    var n: i32 = 0;
    if (warns_align(1, 1, 1) != 0) { n += 1; }
    if (warns_align(1, 2, 1) != 0) { n += 1; }
    if (warns_align(1, 4, 1) != 0) { n += 1; }
    if (warns_align(1, 1, 1) != 0) { n += 1; }
    if (warns_align(1, 2, 1) != 0) { n += 1; }
    if (warns_align(1, 4, 1) != 0) { n += 1; }
    if (warns_align(1, 1, 1) != 0) { n += 1; }
    if (warns_align(1, 2, 1) != 0) { n += 1; }
    if (warns_align(1, 4, 1) != 0) { n += 1; }
    if (warns_align(1, 1, 1) != 0) { n += 1; }
    if (warns_align(1, 2, 1) != 0) { n += 1; }
    if (warns_align(1, 4, 1) != 0) { n += 1; }
    return n + dummy_ca(p);
}

fn test2(p: i32) -> i32 {
    var a: S_ca = S_ca { b0: 0, b1: 0, b2: 0, b3: 0, b4: 0, b5: 0, b6: 0, b7: 0, b8: 0, b9: 0, b10: 0, b11: 0, b12: 0, b13: 0, b14: 0, b15: 0 };
    var n: i32 = 0;
    if (warns_align(1, 16, 0) != 0) { n += 1; }
    if (a.b0 != 0) { n += 100; }
    return n + dummy_ca(p);
}

fn test3(p: i32) -> i32 {
    var n: i32 = 0;
    if (warns_align(1, 1, 2) != 0) { n += 1; }
    return n + dummy_ca(p);
}

fn test4() -> i32 {
    var s: S_ca2 = S_ca2 { a0: 0, a1: 0, a2: 0, a3: 0, a4: 0, a5: 0, a6: 0, a7: 0, a8: 0, a9: 0, a10: 0, a11: 0, a12: 0, a13: 0, a14: 0, a15: 0 };
    var s0: S0_ca = S0_ca { a0: 0, a1: 0, a2: 0, a3: 0, a4: 0, a5: 0, a6: 0, a7: 0, a8: 0, a9: 0, a10: 0, a11: 0, a12: 0, a13: 0, a14: 0, a15: 0 };
    var n: i32 = 0;
    if (warns_align(4, 4, 0) != 0) { n += 1; }
    if (warns_align(4, 4, 0) != 0) { n += 1; }
    if (warns_align(4, 4, 0) != 0) { n += 1; }
    if (s.a0 + s0.a0 != 0) { n += 100; }
    return n;
}

fn func5() -> i32 { return 5; }

fn test5() -> i32 {
    var n: i32 = 0;
    if (warns_align(1, 8, 3) != 0) { n += 1; }
    return n + func5() - 5;
}

fn test6() -> i32 {
    var foo: Foo_ca = Foo_ca { hello: 1, world: 0 };
    var n: i32 = 0;
    if (warns_align(4, 8, 0) != 0) { n += 1; }
    if (foo.hello != 1) { n += 100; }
    return n;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (test0(0) != 2) { bad += 1; }
    if (test1(0) != 0) { bad += 1; }
    if (test2(0) != 1) { bad += 1; }
    if (test3(0) != 0) { bad += 1; }
    if (test4() != 0) { bad += 1; }
    if (test5() != 0) { bad += 1; }
    if (test6() != 1) { bad += 1; }
    if (warns_align(4, 4, 0) != 0) { bad += 1; }
    if (warns_align(1, 16, 0) != 1) { bad += 1; }
    return bad;
}
