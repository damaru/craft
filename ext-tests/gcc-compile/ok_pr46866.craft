// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr46866.c
// tags: portable c89 gcc-ext needs-libc
// c-note: the transparent_union prototype of destroy and the plain
// c-note: void * prototype are one extern "C" function here; the
// c-note: typeof(destroy) pointer _destroy is stored directly as the
// c-note: destroy function value. malloc comes from cinclude stdlib.h.
use st = cinclude("stdlib.h");
struct T {
    destroy: (ptr void) -> void
}
extern "C" {
    fn destroy(t: ptr void) -> void;
}
fn create_empty() -> ptr T {
    var this: ptr T = null;
    unsafe {
        this = st.malloc(sizeof(T)) as ptr T;
        (*this).destroy = destroy;
    }
    return this;
}
fn openssl_crl_load() -> void {
    var this: ptr T = create_empty();
    var tv: ptr void = null;
    unsafe {
        tv = this as ptr void;
    }
    destroy(tv);
}
