// source: refs/rust/src/llvm-project/clang/test/Sema/anonymous-struct-union.c
// tags: sema
// review: fixed E401 migration: 1 read-only global `int_val` became const; 4 accesses wrapped in the statement form `unsafe { ... }`; var globals `int_val2`, `float_val2`, `g_i`, ... (+1 more) kept mutable; earlier review: c-note: the empty `typedef struct {}` and stray `struct {};` are ...
// c-note: upstream checks anonymous struct/union member promotion and its
// diagnostics (no such member, const assignment, duplicate members, stray
// anonymous declarations, deprecated member). SafeC has no anonymous members,
// so every anonymous struct/union is given a named field and the promoted
// accesses are rewritten through that name: x.i -> x.u.i, x.f2 -> x.u2.f2,
// x.d -> x.u2.d, x.a -> x.s.a. The expected-error cases are made well formed:
// test_unqual_references drops the const parameter and the invalid f3 access
// and builds its own local X because a struct parameter is an immutable
// binding; Redecl/s0/s1/s2 get unique member names; the stray anonymous unions
// become named globals and the undeclared references go through them; the
// empty `typedef struct {}` and the stray `struct {};` are dropped; the
// compound-literal assignment gives tmp
// type a_struct as a local; the flexible array becomes [1]i32; and the
// deprecated member is a plain field. main is added.
struct X_u1 { f3: f32, d2: f64 }
struct X_u2_inner { f2: f32, d: f64 }
struct X_u2 { i: i32, f: f32, u: X_u2_inner }
struct X_s { a: i32, b: f32 }

struct X {
    named: X_u1,
    u: X_u2,
    s: X_s,
}

fn test_unqual_references() -> void {
    var x: X = X {
        named: X_u1 { f3: 0.0, d2: 0.0 },
        u: X_u2 { i: 0, f: 0.0, u: X_u2_inner { f2: 0.0, d: 0.0 } },
        s: X_s { a: 0, b: 0.0 },
    };
    x.u.i = 0;
    x.u.f = 0.0;
    x.u.u.f2 = x.u.f;
    x.u.u.d = (x.u.f) as f64;
    x.s.a = 0;
}

struct Redecl_y { pad: i32 }

union Redecl_u { i: i32, f: f32, d: f64, zz: f64 }

struct Redecl {
    x: i32,
    y: Redecl_y,
    u: Redecl_u,
}

const int_val: i32 = 0;
var float_val: f32 = 0.0;

var int_val2: i32 = 0;
var float_val2: f32 = 0.0;

fn f() -> void {
    unsafe { int_val2 = 0; }
    unsafe { float_val2 = 0.0; }
}

var g_i: i32 = 0;
var g_f2: f32 = 0.0;

fn g() -> void {
    unsafe { g_i = 0; }
    unsafe { g_f2 = 0.0; }
}

union s0_u { f0: i32 }

struct s0 { u: s0_u }

struct s1_u { f0: i32 }

struct s1 {
    f0: i32,
    u: s1_u,
}

struct s2_u { a: i32 }

struct s2 { u: s2_u }

struct a_struct { x: i32 }

struct s_s { i: i32 }

struct s {
    s: s_s,
    a: [1]i32,
}

struct s3_s { A: i32 }

struct s3 { s: s3_s }

fn deprecated_anonymous_struct_member() -> void {
    var v: s3 = s3 { s: s3_s { A: 0 } };
    v.s.A = 1;
}

fn main() -> i32 {
    var tmp: a_struct = a_struct { x: 0 };
    return tmp.x;
}
