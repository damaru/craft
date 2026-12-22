// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/strcpy-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the extern prototype before the definition is
// c-note: dropped (definitions need no prototype); s is a var
// c-note: parameter as the body assigns it; __builtin_strcpy
// c-note: is rewritten as cinclude string.h strcpy. The global
// c-note: array address is taken in unsafe.
use st = cinclude("string.h");
var wrkstr_un: [270]c_char = [0, ..];
fn LoadUserAlph(var s: ptr c_char) -> void {
    unsafe {
        s = (&wrkstr_un[0]) as ptr c_char;
    }
    st.strcpy(s, "");
}