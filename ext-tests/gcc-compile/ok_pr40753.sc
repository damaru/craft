// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr40753.c
// tags: portable c89 needs-libc
// c-note: memcpy comes from cinclude string.h. __SIZE_TYPE__ is
// c-note: usize. The tramp pointer and the (char *) cast of the
// c-note: ffi_closure_LINUX64 function are formed inside unsafe by
// c-note: taking the function address first.
use st = cinclude("string.h");
struct ffi_cif {
    nargs: c_uint
}
struct ffi_closure {
    tramp: [24]c_char,
    cif: ptr ffi_cif
}
extern "C" {
    fn ffi_closure_LINUX64() -> void;
}
fn ffi_prep_closure_loc(closure: ptr ffi_closure, cif: ptr ffi_cif) -> i32 {
    var dst: ptr void = null;
    var src: ptr const void = null;
    unsafe {
        var tramp: ptr ptr void = (&(*closure).tramp[0]) as ptr void as ptr ptr void;
        dst = tramp as ptr void;
        src = ((&ffi_closure_LINUX64) as ptr void) as ptr const void;
        (*closure).cif = cif;
    }
    st.memcpy(dst, src, 16);
    return 0;
}
