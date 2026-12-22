// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr52074.c
// tags: portable c89 gcc-ext
// c-note: __attribute__((packed)) becomes pragma(align(1)) on
// c-note: struct S. The string literals are named str consts and
// c-note: converted with raw_ptr inside unsafe.
pragma(align(1))
struct S {
    d: ptr const c_char,
    e: ptr const c_char
}
const lit1: str = "abcdef";
const lit2: str = "ghijk";
fn foo(p: ptr ptr const c_char, q: ptr S) -> void {
    unsafe {
        *p = raw_ptr(lit1) as ptr const c_char;
        (*q).d = raw_ptr(lit2) as ptr const c_char;
    }
}
