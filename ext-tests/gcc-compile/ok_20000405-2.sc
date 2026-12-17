// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20000405-2.c
// tags: portable c89
// c-note: the bool result of l == 0 is cast back to i32 for the int param.
extern "C" {
    fn foo(x: i32) -> void;
}
fn bar(l: c_ulong) -> void {
    foo((l == 0) as i32);
}
