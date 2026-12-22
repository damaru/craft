// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20010113-1.c
// tags: portable c89
// c-note: the anonymous structs are named; the item-level initializer
// c-note: &(&(v.p))->y cannot form (no unsafe context at item level), so
// c-note: z is left null.
struct inner_p {
    x: i32,
    y: i32,
}
struct outer_v {
    p: inner_p,
}
var v: outer_v = outer_v { p: inner_p { x: 0, y: 0 } };
var z: ptr i32 = null;