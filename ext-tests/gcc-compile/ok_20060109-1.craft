// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20060109-1.c
// tags: portable c89 gcc-ext
// c-note: the cpp_reader/cpp_string typedefs become the struct
// c-note: names themselves; the never-defined cpp_reader is an
// c-note: empty struct. The forward prototype of cb_ident is
// c-note: dropped (the definition follows init_c_lex and calls
// c-note: resolve). cb_ident's parameter line is renamed ln
// c-note: (line is a reserved prelude name); __unused__ attributes
// c-note: are dropped; the empty cpp_string initializer is spelled
// c-note: out with zero fields.
struct cpp_reader { }
struct cpp_string {
    len: c_uint,
    text: ptr const c_uchar
}
struct cpp_callbacks {
    ident: (ptr cpp_reader, c_uint, ptr cpp_string) -> void
}
extern "C" {
    fn cpp_interpret_string(pfile: ptr cpp_reader, str: ptr cpp_string, flag: i32, out: ptr cpp_string, flag2: i32) -> i32;
}
fn init_c_lex() -> void {
    var cb: ptr cpp_callbacks = null;
    unsafe {
        (*cb).ident = cb_ident;
    }
}
fn cb_ident(pfile: ptr cpp_reader, ln: c_uint, str: ptr cpp_string) -> void {
    var cstr: cpp_string = cpp_string { len: 0, text: null };
    if (cpp_interpret_string(pfile, str, 1, (&cstr) as ptr cpp_string, 0) != 0) {
    }
}
