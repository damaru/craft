// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20040705-1.c
// tags: portable c89 gcc-ext needs-libc
// c-note: __builtin_memcpy rewritten as libc memcpy via cinclude.
// c-note: extern char foo[], bar[] given concrete [7]c_char storage
// c-note: (7 is the copy length used at the only call site); element
// c-note: pointers formed inside unsafe.
use st = cinclude("string.h");
var foo: [7]c_char = [0, ..];
var bar: [7]c_char = [0, ..];
fn f() -> void {
    var fp: ptr c_char = null;
    var bp: ptr c_char = null;
    var dv: ptr void = null;
    var sv: ptr const void = null;
    unsafe {
        fp = (&foo[0]) as ptr c_char;
        bp = (&bar[0]) as ptr c_char;
        dv = (fp as ptr void);
        sv = (bp as ptr const void);
    }
    st.memcpy(dv, sv, 7 as usize);
}
