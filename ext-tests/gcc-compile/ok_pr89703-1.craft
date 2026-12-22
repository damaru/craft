// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr89703-1.c
// tags: portable c89 gcc-ext
// c-note: __SIZE_TYPE__ maps to usize. The extern char c[2]
// c-note: becomes a defined var global (extern data is E114);
// c-note: its address and the stores through q are in unsafe.
// c-note: The C declarations of strlen/strnlen return char *
// c-note: and are kept as written.
extern "C" {
    fn strlen(s: ptr const c_char) -> ptr c_char;
    fn strnlen(s: ptr const c_char, n: usize) -> ptr c_char;
}
var c: [2]c_char = [0 as c_char, 0 as c_char];
fn foo(q: ptr ptr c_char) -> void {
    unsafe {
        q[0] = strlen((&c[0]) as ptr const c_char);
        q[1] = strnlen((&c[0]) as ptr const c_char, 2);
    }
}
