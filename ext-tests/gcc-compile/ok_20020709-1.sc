// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20020709-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the anonymous union is named and moved to file scope;
// c-note: __attribute__((__pure__)) and __const are dropped; atof is
// c-note: declared in an extern "C" block.
union bar_u {
    val: f64,
    a: c_uint,
    b: c_uint,
}
extern "C" {
    fn atof(s: ptr const c_char) -> f64;
}
fn bar(s: ptr c_char) -> void {
    var u: bar_u = bar_u { val: 0.0 };
    var sc: ptr const c_char = null;
    unsafe {
        sc = s as ptr const c_char;
    }
    var v: f64 = atof(sc);
    unsafe {
        u.val = v;
    }
}
