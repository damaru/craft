// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr17558.c
// tags: portable c89
// c-note: The incomplete struct font is given an empty file-scope
// c-note: definition solely as the cast target; the field named type
// c-note: is renamed type_ (reserved word); register is dropped. The
// c-note: pointer casts between xobject and font are inside unsafe.
struct xobject {
    type_: c_char
}
struct font {
}
fn t1_Xform(obj: ptr xobject) -> ptr xobject {
    var F: ptr font = null;
    unsafe {
        F = obj as ptr font;
        return F as ptr xobject;
    }
}
