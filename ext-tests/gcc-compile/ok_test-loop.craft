// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/test-loop.c
// tags: portable c89
// c-note: K&R definitions normalized (implicit int main returning
// c-note: 0 at fall-off). foo() has no declaration in C (implicit
// c-note: int); declared extern "C".
extern "C" {
    fn foo() -> i32;
}
fn main() -> i32 {
    for (var i: i32 = 100; i >= -1; i -= 1) {
        foo();
    }
    return 0;
}
