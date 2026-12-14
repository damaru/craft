// source: refs/rust/src/llvm-project/clang/test/Sema/PowerPC/aix-pragma-align-packed-warn.c
// tags: sema powerpc
// review: ok
// c-note: upstream warns only about `#pragma align(packed)` under the AIX XL
// compat flag; the structs themselves are the test. SafeC has no preprocessor
// pragmas, so the pragma is dropped. It also has no bit-field struct members,
// so every bit-field member becomes a full field of the same C type and the
// zero-width bit-fields (`int : 0;`) are dropped, which leaves A, B and E with
// the same names and field order. main is added for the run-mode area.
struct A { s1: c_short, s2: c_short }

struct B { a: c_short, b: c_short, c: i32 }

struct C { x: i32, y: i32, z: i32 }

struct D { d: f64, a: A }

struct E { a: i32, b: i32 }

fn build() -> i32 {
    var a: A = A { s1: 1, s2: 2 };
    var b: B = B { a: 3, b: 4, c: 5 };
    var c: C = C { x: 6, y: 7, z: 8 };
    var d: D = D { d: 0.0, a: a };
    var e: E = E { a: 9, b: 10 };
    return (a.s1 as i32 - 1) + (b.c - 5) + (c.z - 8) + (d.a.s2 as i32 - 2) + (e.b - 10);
}

fn main() -> i32 {
    return build();
}
