// source: refs/rust/src/llvm-project/clang/test/Sema/decl-hidden-in-c++.c
// tags: sema c++-compat
// review: fixed E401 migration: 3 accesses to the var struct globals `b`/`f` wrapped in the statement form `unsafe { ... }`; `const` is not usable here because an item const struct literal is E601 (ISS-181)
// c-note: upstream is -verify for C (good), -Wc++-hidden-decl/-Wc++-compat, and
// -x c++: structs/enums defined inside struct A/C warn "not visible in C++"
// when later named at file scope or as field/param types, and are errors
// (incomplete type) in C++. SafeC has no C++ mode and every type is
// file-scoped, so the inner types are hoisted to item level with distinct
// names: B->Bdecl (struct B), E->Edecl (enum E, field kept i32 in A because
// enum-typed fields are a known gap), F->Fdecl (struct F). Struct X's fields
// of type B/E become i32 (its actual use in C++ is invalid/incomplete; the
// C-good shape keeps them declared). struct Y / Z1 / Z2 are kept as nested
// structs named Z1/Z2 (field of struct type lowers, probed). The param
// `func(inner: B)` uses Bdecl; other_func's local `struct B b;` becomes a
// local Bdecl zero-init. Because the C-good translation is well formed and
// main is added for run mode (C test has no main), it checks/builds/runs:
// the -Wc++-hidden-decl warning and the C++ errors have no SafeC equivalent
// and are dropped. Nested-type *values*: struct B bs = Bdecl{x:1} etc.
struct Bdecl {
    x: i32,
}

enum Edecl {
    One,
}

struct A {
    bs: Bdecl,
    es: i32,
    y: i32,
}

struct Fdecl {
    x: i32,
}

struct D {
    f: Fdecl,
}

struct C {
    d: D,
}

struct X {
    b: i32,
    e: i32,
}

struct Z1 {
    x: i32,
}

struct Z2 {
    inner_zs: Z1,
}

struct Y {
    zs: Z1,
    more_zs: Z2,
}

var b: Bdecl = Bdecl { x: 1 };

var e: i32 = 0;

var f: Fdecl = Fdecl { x: 2 };

fn func(bv: Bdecl) -> void {
}

fn other_func(ev: i32) -> void {
    var bv2: Bdecl = Bdecl { x: 0 };
}

fn main() -> i32 {
    var av: A = A { bs: Bdecl { x: 1 }, es: 0, y: 3 };
    if (av.bs.x != 1) { return 1; }
    if (av.y != 3) { return 2; }
    unsafe { if (b.x != 1) { return 3; } }
    unsafe { if (f.x != 2) { return 4; } }
    var yv: Y = Y { zs: Z1 { x: 5 }, more_zs: Z2 { inner_zs: Z1 { x: 6 } } };
    if (yv.zs.x != 5) { return 5; }
    if (yv.more_zs.inner_zs.x != 6) { return 6; }
    unsafe { func(b); }
    other_func(0);
    return 0;
}
