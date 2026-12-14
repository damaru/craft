// source: refs/rust/src/llvm-project/clang/test/Sema/struct-cast.c
// tags: sema
// review: ok
// c-note: upstream expects no diagnostics: assigning a struct value returned
// by a function call, via a C compound cast `(struct S)foo()`. SafeC has no
// cast-expression form, so the cast is dropped and the call result is
// assigned directly; foo is a definition returning an S value. fn main
// added for run mode.
struct S {
    one: i32,
    two: i32
}

fn foo() -> S {
    return S { one: 1, two: 2 };
}

fn main() -> i32 {
    var tmp: S = S { one: 0, two: 0 };
    tmp = foo();
    if (tmp.one != 1) { return 1; }
    if (tmp.two != 2) { return 1; }
    return 0;
}
