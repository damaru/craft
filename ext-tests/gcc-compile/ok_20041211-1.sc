// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20041211-1.c
// tags: portable c89 gcc-ext
// c-note: the uninitialized const char q is zero-initialized (SafeC
// c-note: locals need a value); __inline is dropped.
extern "C" {
    fn dummy_use(p: ptr const c_char) -> void;
}
fn f(p: ptr const c_char) -> void {
    var q: c_char = 0;
    dummy_use(p);
    f((&q) as ptr const c_char);
}
fn crash() -> void {
    var p0: ptr const c_char = null;
    f(p0);
}
