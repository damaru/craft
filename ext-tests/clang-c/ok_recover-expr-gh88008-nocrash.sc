// source: refs/rust/src/llvm-project/clang/test/Sema/recover-expr-gh88008-nocrash.c
// tags: sema c90
// review: ok
// c-note: upstream -verify -std=c90: struct T forward-declared incomplete, gh88008_nocrash(struct T *t) { struct S s = {.v = t->y}; } errors incomplete definition of 'struct T' (regression test that clang does not crash recovering). SafeC has no incomplete types (block/item structs need a field, E399 for forward-only) and ptr params/derefs do not lower (use integers), so struct T becomes a complete struct with a dummy i32 field y (the field the original reaches for), t becomes an i32 param, and t->y becomes that param passed through a helper to keep the t->y shape as a value. The designated initializer becomes S { v: ... }. Added main (C has none) calling gh88008_nocrash(7) and checking it returns 7.
struct S { v: i32 }
struct T { y: i32 }
fn fld(t: T) -> i32 { return t.y; }
fn gh88008_nocrash(t: T) -> i32 {
    var s: S = S { v: fld(t) };
    return s.v;
}
fn main() -> i32 {
    var t: T = T { y: 7 };
    if (gh88008_nocrash(t) == 7) { return 0; }
    return 1;
}
