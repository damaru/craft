// source: refs/rust/src/llvm-project/clang/test/Sema/anonymous-struct-union-c11.c
// tags: sema c11
// review: ok
// c-note: expected-no-diagnostics in C11 mode (the c99 RUN only warns that
// anonymous structs/unions are a C11 extension). SafeC has no anonymous
// aggregate members, so the inner struct and union are given names and reached
// through them (s.b -> s.inner.b, t.b -> t.u.b); the fields and the union
// layout are unchanged. main is added for the run-mode area.
struct s_inner { b: i32 }
struct s { a: i32, inner: s_inner }

union t_union { b: i32 }
struct t { a: i32, u: t_union }

fn main() -> i32 { unsafe {
    var s1: s = s { a: 1, inner: s_inner { b: 2 } };
    var t1: t = t { a: 3, u: t_union { b: 4 } };
    if (s1.a != 1 || s1.inner.b != 2) { return 1; }
    if (t1.a != 3 || t1.u.b != 4) { return 2; }
    return 0;
} }
