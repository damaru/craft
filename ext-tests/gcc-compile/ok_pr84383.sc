// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr84383.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_strncpy is rewritten as a plain strncpy declared by
// c-note: hand in an extern block (cinclude string.h has no strncpy);
// c-note: c passes as (&c[0]) as ptr S, and b is cast to ptr const c_char
// c-note: inside unsafe for the call.
struct S {
    s: ptr c_char
}
extern "C" {
    fn bar(x: ptr S) -> void;
    fn strncpy(d: ptr c_char, s: ptr const c_char, n: usize) -> ptr c_char;
}
fn foo(a: i32, b: ptr c_char) -> void {
    var c: [4]S = [S { s: null }, ..];
    bar((&c[0 as usize]) as ptr S);
    unsafe {
        strncpy(c[a as usize].s, b as ptr const c_char, 32 as usize);
        c[a as usize].s[31 as usize] = 0 as c_char;
    }
    bar((&c[0 as usize]) as ptr S);
}
