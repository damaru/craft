// source: refs/rust/src/llvm-project/clang/test/Parser/traditional_arg_scope.c
// tags: parser c99
// review: ok
// c-note: upstream (-verify -std=c99) uses K&R definitions:
// int x(a) int a; {return a;} well-formed (a in scope in body),
// int y(b) int b; {return a;} error (a not in scope, b is),
// int a(a)int a;{a=10;return a;} (PR2332, param shadows global a).
// SafeC has no K&R parameter lists; each becomes a modern fn with the
// named i32 param. The ill-formed y body referencing undeclared a
// becomes a well-formed analogue returning its own param b (ok_ file
// must be well formed while keeping shape; the scope-error has no SafeC
// form and is dropped, noted here). Assigning to a param is E003, so
// a_fn copies its param to a local then assigns 10 (return instead of
// param assignment). `test` reserved not relevant; names x_fn/y_fn/a_fn
// avoid clashing with globals. Added fn main() -> i32 (C test has none)
// checking x_fn(3)==3, y_fn(4)==4, a_fn(0)==10.
fn x_fn(a: i32) -> i32 { return a; }
fn y_fn(b: i32) -> i32 { return b; }
fn a_fn(a: i32) -> i32 {
    var v: i32 = a;
    v = 10;
    return v;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (x_fn(3) != 3) { bad += 1; }
    if (y_fn(4) != 4) { bad += 1; }
    if (a_fn(0) != 10) { bad += 1; }
    return bad;
}
