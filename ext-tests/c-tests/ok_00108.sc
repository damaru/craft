// source: refs/c-testsuite/tests/single-exec/00108.c
// tags: portable c89 needs-cpp
// review: ok
// c-note: the two identical foo prototypes collapse to one; a bodiless fn
// declaration is only allowed in a compiler-provided unit, so foo gets a body
const FOO: i32 = 0;
fn foo() -> i32 {
    return 0;
}
fn main() -> i32 {
    return FOO;
}
