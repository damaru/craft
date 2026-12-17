// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20050801-1.c
// tags: portable c89 gcc-ext
// c-note: __inline becomes plain fn; the function-local enum is
// c-note: lifted to file scope as name_p_e (local type definitions
// c-note: are not implemented, E399).
enum name_p_e { A = 1 }
fn libc_name_p() -> void { }
fn nothrow_libfn_p() -> void {
    libc_name_p();
}
