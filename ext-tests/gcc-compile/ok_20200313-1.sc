// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20200313-1.c
// tags: portable c89 gcc-ext needs-libc
// c-note: __builtin_memcpy is rewritten as libc memcpy via cinclude.
// c-note: The global void *a is a var global read inside unsafe.
// c-note: The union type/member are renamed cu/cval/d (c was the type).
use st = cinclude("string.h");
union cu {
    cval: f64,
    d: [8]c_char
}
var a: ptr void = null;
extern "C" {
    fn bar(v: cu) -> void;
}
fn foo() -> void {
    var b: cu = cu { d: [0, ..] };
    var av: ptr void = null;
    var dp: ptr void = null;
    unsafe {
        av = a;
        dp = (&b.d[0]) as ptr void;
    }
    st.memcpy(dp, av, 8 as usize);
    bar(b);
}
