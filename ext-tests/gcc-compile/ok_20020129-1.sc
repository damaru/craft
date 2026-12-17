// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20020129-1.c
// tags: portable c89
// c-note: the typedef int (*B)(int) becomes the alias Bfn. bar is an
// c-note: extern "C" declaration. The static local A becomes the
// c-note: file-scope var a_g; calling through (B) &a reinterprets its
// c-note: address as a function pointer; a direct cast is E314, so
// c-note: the pointer bytes are copied with memcpy inside unsafe.
struct A_s {
    a: [10]c_longlong
}
type Bfn = (i32) -> i32;
var a_g: A_s = A_s {};
extern "C" {
    fn bar(a: ptr A_s) -> void;
    fn memcpy(d: ptr void, s: ptr const void, n: usize) -> ptr void;
}
fn foo() -> void {
    var ap: ptr A_s = null;
    var fp: Bfn = null;
    unsafe {
        ap = (&a_g) as ptr A_s;
        memcpy((&fp) as ptr void, ap as ptr const void, sizeof(Bfn));
    }
    bar(ap);
    var res: i32 = fp(1);
}
