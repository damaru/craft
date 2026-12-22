// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/c2.c
// tags: portable c89
// c-note: K&R definition normalised; implicit-int parameter becomes
// c-note: i32 and bar (implicitly declared in C) is an extern "C"
// c-note: declaration returning i32. The dg -std=gnu89 line is dropped.
extern "C" {
    fn bar(a: i32) -> i32;
}
fn foo(a: i32) -> void {
    bar(a);
    bar(a);
}
