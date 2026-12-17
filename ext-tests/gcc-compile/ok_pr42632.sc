// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr42632.c
// tags: portable c89 gcc-ext
// c-note: static inline and always_inline attributes are dropped.
// c-note: The three functions call each other in a cycle, which
// c-note: SafeC cannot declare forward; __pskb_trim calls the target
// c-note: through the file-scope fn variable g_trim (initialised to
// c-note: ___pskb_trim), preserving every call edge. The C definition
// c-note: of ___pskb_trim after its declaration is folded into this
// c-note: single definition.
var g_trim: () -> i32 = ___pskb_trim;
fn __pskb_trim() -> i32 {
    var r: i32 = 0;
    unsafe {
        r = g_trim();
    }
    return r;
}
fn pskb_trim() -> i32 {
    return __pskb_trim();
}
fn ___pskb_trim() -> i32 {
    pskb_trim();
    return 0;
}
