// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/930607-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: typedef void f() / f *pf become the void_fn/pf type
// c-note: aliases. The global i is read inside unsafe. Casting the
// c-note: long value to a function pointer is E314, so the pointer
// c-note: bytes are copied into fp with memcpy and fp is called.
type void_fn = () -> void;
type pf = ptr void_fn;
var i: c_longlong = 0;
extern "C" {
    fn memcpy(d: ptr void, s: ptr const void, n: usize) -> ptr void;
}
fn g() -> void {
    var p: c_longlong = 0;
    unsafe {
        p = i;
    }
    var fp: pf = null;
    unsafe {
        var lp: c_long = p as c_long;
        memcpy((&fp) as ptr void, (&lp) as ptr const void, sizeof(pf));
        (*fp)();
    }
}
