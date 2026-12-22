// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20050105-1.c
// tags: portable c89
// c-note: the incomplete struct S is concretized as an empty struct
// c-note: (only pointers to it are used); the dg -fpermissive option
// c-note: line is dropped.
struct S { }
extern "C" {
    fn bar(p: ptr S) -> void;
}
fn foo(x: ptr void) -> void {
    unsafe {
        bar(x as ptr S);
    }
}
