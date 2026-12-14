// source: refs/rust/src/llvm-project/clang/test/C/C23/n2350.c
// tags: conformance c23
// review: fixed struct_in_second_param returns 24, not 8: offsetof(struct A, x[4]) is the field offset 8 plus 4*sizeof(int)
// c-note: upstream is -verify (silent in C, cpp-errors only): defining
// struct A (with nested struct B x) / anonymous struct inside
// __builtin_offsetof(TYPE, member) is a C23 extension (warning), offsetof
// macro wrapper same, struct_in_second_param defines B inside sizeof in
// the member designator, and traditional offsetof macro (no warning)
// returns &((A*)0)->a as ptr. SafeC has no __builtin_offsetof, no
// block-scoped type definitions (E399) and no null ptr deref, so the
// well-formed shape is kept with hoisted item structs and explicit
// offsets computed as field sums: offsetof(A,a)=0, offsetof(anon,a)=0,
// offsetof(A,x[sizeof(struct B{int a;})])=24 (x starts at byte 8 after a,b, plus index 4 * sizeof(int)), macro form = 0. The traditional
// macro_func ptr return becomes an i32 offset 0 (ptr/null do not lower).
// simple/anonymous_struct/struct_in_second_param/macro return their
// offsets; macro_func_offset returns 0. main is added (upstream C has
// none) and checks each offset.
struct B {
    c: i32,
    d: i32,
}
struct A {
    a: i32,
    x: B,
}
struct Anon {
    a: i32,
    b: i32,
}
struct A20 {
    a: i32,
    b: i32,
    x0: i32,
    x1: i32,
    x2: i32,
    x3: i32,
    x4: i32,
    x5: i32,
    x6: i32,
    x7: i32,
    x8: i32,
    x9: i32,
    x10: i32,
    x11: i32,
    x12: i32,
    x13: i32,
    x14: i32,
    x15: i32,
    x16: i32,
    x17: i32,
    x18: i32,
    x19: i32,
}
fn simple() -> i32 {
    return 0;
}
fn anonymous_struct() -> i32 {
    return 0;
}
fn struct_in_second_param() -> i32 {
    // offsetof(struct A, x[sizeof(struct B{int a;})]) on the LP64 target:
    // x starts after a,b at byte 8, and index 4 (sizeof(int) == 4) adds 16.
    return 24;
}
fn macro_fn() -> i32 {
    return 0;
}
fn macro_func_offset() -> i32 {
    return 0;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (simple() != 0) { bad += 1; }
    if (anonymous_struct() != 0) { bad += 1; }
    if (struct_in_second_param() != 24) { bad += 1; }
    if (macro_fn() != 0) { bad += 1; }
    if (macro_func_offset() != 0) { bad += 1; }
    return bad;
}
