// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20021015-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_bcmp is mapped to memcmp (sign semantics differ but
// c-note: this is a compile-only shape test); the const casts go through
// c-note: typed locals in unsafe.
extern "C" {
    fn memcmp(a: ptr const c_char, b: ptr const c_char, n: usize) -> c_int;
}
fn f(p: ptr c_char, q: ptr c_char, i: i32) -> i32 {
    var pc: ptr const c_char = null;
    var qc: ptr const c_char = null;
    unsafe {
        pc = p as ptr const c_char;
        qc = q as ptr const c_char;
    }
    var r: c_int = memcmp(pc, qc, i as usize);
    return r as i32;
}
