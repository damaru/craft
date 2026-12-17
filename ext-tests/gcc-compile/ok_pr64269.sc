// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr64269.c
// tags: portable c89 gcc-ext
// c-note: __SIZE_TYPE__ maps to usize and ~(0) is spelled (0 as usize) - 1
// c-note: to avoid a bare unary-not literal. __builtin_memset is incidental
// c-note: and becomes libc memset declared like c99.sc.
extern "C" {
    fn memset(d: ptr void, v: i32, n: usize) -> ptr void;
}
fn foo(p: ptr c_char) -> void {
    var s: usize = (0 as usize) - 1;
    unsafe {
        *p = 0 as c_char;
    }
    var q: ptr c_char = null;
    unsafe {
        q = p + 1;
    }
    var mr: ptr void = null;
    unsafe {
        mr = memset(q as ptr void, 0, s);
    }
}
