// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr40432.c
// tags: portable c89
// c-note: the incomplete struct something is an empty struct (only
// c-note: its pointer is used). The union field write and the whole
// c-note: union assignment through target are inside unsafe.
struct something {
}
union U {
    sth: ptr something,
    nothing: ptr void
}
fn foo(target: ptr U, p: ptr void) -> void {
    var u: U = U { nothing: null };
    unsafe {
        u.nothing = p;
        *target = u;
    }
}
