// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/paste5.c
// tags: portable needs-cpp c99
// c-note: dg-do compile; glue(a,b)=a##b, struct(x)=B(x), E(x)=struct x,
// c-note: FG=(22) hand-resolved. E(glue(F,G)) expands to B(FG) i.e.
// c-note: B(22), written out directly. The E(glue(F,*)) line is a
// c-note: dg-error (F* is not a valid preprocessing token) and has no
// c-note: SafeC form, so it is dropped. main added (compile-only file).
extern "C" {
    fn B(x: c_int) -> void;
}
fn foo() -> void {
    B(22);
    return;
}
fn main() -> i32 {
    return 0;
}
