// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/packed-aligned-1.c
// tags: portable c89 gcc-ext needs-libc
// c-note: the packed and aligned attributes on the single-field
// c-note: struct are dropped (no layout or sizeof assertion
// c-note: observes them); the struct tag c becomes c_s. The f
// c-note: prototype becomes an extern "C" declaration. The ptr
// c-note: parameter is renamed pp (ptr is reserved) and is var
// c-note: because the body steps it; the step and the *pp read
// c-note: are inside unsafe.
struct c_s {
    a: f64
}
extern "C" {
    fn f(p: ptr c_s, v: c_s) -> void;
}
fn g(var pp: ptr c_s) -> void {
    unsafe {
        pp = pp + 1;
        f(pp, *pp);
    }
}
