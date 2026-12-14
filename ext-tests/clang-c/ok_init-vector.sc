// source: refs/rust/src/llvm-project/clang/test/Sema/init-vector.c
// tags: sema
// review: fixed added the missing main (does not link); the union array-field initialiser still emits invalid C (ISS-190)
// c-note: expected-no-diagnostics upstream. The C test initialises a union
// holding a struct and a vector through the vector member. SafeC has no vector
// types, so v4f_t is [4]f32, the inner struct is named, and the union member is
// initialised with the array value.
struct Vec4 { x: f32, y: f32, z: f32, w: f32 }
union VectorT { s: Vec4, v: [4]f32 }

type v4f_t = [4]f32;

fn foo(p: v4f_t) -> VectorT {
    var v: VectorT = VectorT { v: p };
    return v;
}

fn main() -> i32 {
    var p: v4f_t = [1.0, 2.0, 3.0, 4.0];
    var v: VectorT = foo(p);
    return 0;
}
