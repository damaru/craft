// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/packed-1.c
// tags: portable c89 gcc-ext
// c-note: the packed attribute on the single pointer field is
// c-note: dropped (no layout or sizeof assertion observes it).
// c-note: The struct tag s becomes s_s. The field store through
// c-note: the b global is inside unsafe.
struct s_s {
    e: i32
}
struct rbuf {
    p: ptr s_s
}
var x: s_s = s_s { e: 0 };
var b: ptr rbuf = null;
fn f() -> void {
    unsafe {
        (*b).p = (&x) as ptr s_s;
    }
}
