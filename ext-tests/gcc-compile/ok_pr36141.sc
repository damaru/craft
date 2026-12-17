// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr36141.c
// tags: portable c89
// c-note: the function-local struct definitions move to file scope
// c-note: (local type definitions are rejected). Casting the function
// c-note: ffi_closure_unix to a struct pointer is spelled address-first
// c-note: ((&f) as ptr void) as ptr ia64_fd inside unsafe. tramp is
// c-note: uninitialised in C and is spelled null.
struct ia64_fd_s { code_pointer: c_ulonglong, gp: c_ulonglong }
struct ffi_ia64_trampoline_s { code_pointer: c_ulonglong }
extern "C" {
    fn ffi_closure_unix() -> void;
}
fn ffi_prep_closure_loc() -> void {
    unsafe {
        var fd: ptr ia64_fd_s = ((&ffi_closure_unix) as ptr void) as ptr ia64_fd_s;
        var tramp: ptr ffi_ia64_trampoline_s = null;
        (*tramp).code_pointer = (*fd).code_pointer;
    }
}
