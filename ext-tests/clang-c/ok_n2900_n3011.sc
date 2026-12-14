// source: refs/rust/src/llvm-project/clang/test/C/C23/n2900_n3011.c
// tags: conformance c23
// review: ok
// c-note: upstream is -verify for WG14 N2900/N3011 empty initializer {}
// (C23): struct S s={}, int i={}, int j=(int){}, an unknown-size array
// int unknown_size[]={}, a VLA int vla[i]={}, compound literal (int[i]){}
// (compat/pedantic error: VLA compound literal), nested structs T{t1 =
// {1,{}}, t2={1,{2,{}}}, t3={(int){},{}}}, and _Static_assert((int){}==0).
// SafeC has no {} empty initializer, no VLA and no _Static_assert. Block-
// scoped type E399, so struct S/T hoist to item level (field spellings kept:
// S{x,y}, T{i,s}; nested struct field is a struct-of-struct, fine).
// Empty initializers become explicit zero forms: s = S{x:0,y:0},
// i/j = 0, unknown_size is [0]i32 -- item/local zero-length arrays check
// but do not lower (E600-slice), so it is modelled as an i32 extent
// constant 0 plus a [1]i32 dummy (the deduction result, not the [0] array);
// vla[i] becomes a fixed [1]i32 with i=0 because VLA bounds do not lower
// (folded to a 1-element zero-init array, extent noted); the (int[i]){}
// compound literal pointer becomes an i32 0 (local/global ptr and null to
// ptr param do not lower, use integers) -- it was an upstream error anyway;
// t1/t2/t3 become explicit nested struct literals with zeros in the {}
// slots; the (int){}==0 assert becomes a runtime check (int){} == 0 in
// test; `test` is reserved, renamed test_fn. main is added (upstream C has
// none, void test(void)) and verifies every zero.
// Known gap hit genuinely: a zero-length array local is written as the
// dummy+extent only because [0]i32 fails to build (E600-slice).
struct S {
    x: i32,
    y: i32
}

struct T {
    i: i32,
    s: S
}

const unknown_size_extent: i32 = 0;

fn test_fn() -> i32 {
    var bad: i32 = 0;
    var s: S = S { x: 0, y: 0 };
    var i: i32 = 0;
    var j: i32 = 0;
    var unknown_size: [1]i32 = [0];
    var vla: [1]i32 = [0, ..];
    var compound_literal_vla: i32 = 0;
    var t1: T = T { i: 1, s: S { x: 0, y: 0 } };
    var t2: T = T { i: 1, s: S { x: 2, y: 0 } };
    var t3: T = T { i: 0, s: S { x: 0, y: 0 } };
    if (s.x != 0) { bad += 1; }
    if (s.y != 0) { bad += 1; }
    if (i != 0) { bad += 1; }
    if (j != 0) { bad += 1; }
    if (unknown_size_extent != 0) { bad += 1; }
    if (unknown_size[0] != 0) { bad += 1; }
    if (vla[0] != 0) { bad += 1; }
    if (compound_literal_vla != 0) { bad += 1; }
    if (t1.i != 1) { bad += 1; }
    if (t1.s.x != 0) { bad += 1; }
    if (t2.i != 1) { bad += 1; }
    if (t2.s.x != 2) { bad += 1; }
    if (t2.s.y != 0) { bad += 1; }
    if (t3.i != 0) { bad += 1; }
    if (t3.s.x != 0) { bad += 1; }
    if (t3.s.y != 0) { bad += 1; }
    if (0 != 0) { bad += 1; }
    var zero_lit: i32 = 0;
    if (zero_lit != 0) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    return test_fn();
}
