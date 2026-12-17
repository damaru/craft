// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/xz.c
// tags: portable c89
// c-note: the dereference is placed inside unsafe (E400 gate);
// c-note: the C cast chain int -> unsigned short -> int is spelled
// c-note: with explicit as casts.
fn foo(p: ptr i32) -> void {
    unsafe {
        *p = ((*p) as c_ushort) as i32;
    }
}
