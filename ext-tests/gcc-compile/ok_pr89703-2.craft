// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr89703-2.c
// tags: portable c89 gcc-ext
// c-note: __SIZE_TYPE__ maps to usize. The one-element string
// c-note: literal becomes a local c_char array whose address is
// c-note: passed to memcpy. The extern char c[2] becomes a
// c-note: defined var global; all accesses are in unsafe.
extern "C" {
    fn memcpy(dst: ptr void, src: ptr const void, n: usize) -> ptr void;
    fn strlen(s: ptr const c_char) -> ptr c_char;
}
var c: [2]c_char = [0 as c_char, 0 as c_char];
fn foo(q: ptr ptr c_char) -> void {
    var lit: [2]c_char = ['a' as c_char, 0 as c_char];
    unsafe {
        memcpy((&c[0]) as ptr void, (&lit[0]) as ptr const void, 2);
        q[0] = strlen((&c[0]) as ptr const c_char);
    }
}
