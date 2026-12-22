// source: refs/c-testsuite/tests/single-exec/00122.c
// tags: portable c89 needs-cpp
// review: ok
// c-note: the macro F(a, b) a makes F(, 1) expand to nothing, so the C
// statement is return 0; the fn keeps both parameters and the call passes
// 0 for the empty first argument
fn F(a: i32, b: i32) -> i32 {
    return a;
}
fn main() -> i32 {
    return F(0, 1);
}