// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr39983.c
// tags: portable c89
// c-note: A is a pointer-to-struct alias, spelled with a named struct
// c-note: A_s. The extern a/b arrays are defined const globals. The
// c-note: static const int* c[] is built as a local inside unsafe; the
// c-note: (int*) casts are the pointer casts there. x/y are null
// c-note: initialised pointers and are dereferenced as written.
struct A_s {
    p: ptr i32
}
type A = ptr A_s;
const a: [1]i32 = [0];
const b: [1]i32 = [0];
fn foo() -> void {
    var x: A = null;
    var y: A = null;
    unsafe {
        var c: [1]ptr i32 = [null];
        c[0] = (&b[0]) as ptr i32;
        (*x).p = c[0];
        (*y).p = (&a[0]) as ptr i32;
    }
}
