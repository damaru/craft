// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20001024-1.c
// tags: portable c89 needs-libc
// c-note: __SIZE_TYPE__ size_t becomes usize. The incomplete struct Baz
// c-note: gets an empty definition (a forward declaration followed by
// c-note: use has no SafeC form). context is cast to ptr void for
// c-note: memset inside unsafe.
struct Baz { }
extern "C" {
    fn memset(d: ptr void, c: c_int, n: usize) -> ptr void;
}
fn quux(context: ptr Baz) -> void {
    var p: ptr void = null;
    unsafe {
        p = context as ptr void;
    }
    var mr: ptr void = memset(p, 0, 4 as usize);
}
