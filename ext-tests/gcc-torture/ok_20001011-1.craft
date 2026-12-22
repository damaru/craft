// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20001011-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __FUNCTION__ in main is the string literal "main"; both call sites
// c-note: keep it in a named str converted with raw_ptr to ptr const c_char
// c-note: inside unsafe. foo returns 0/1 from strcmp without c_int cast.
extern "C" {
    fn abort() -> void;
    fn strcmp(a: ptr const c_char, b: ptr const c_char) -> c_int;
}
fn foo(a: ptr const c_char) -> i32 {
    var lit: str = "main";
    unsafe {
        if (strcmp(a, raw_ptr(lit) as ptr const c_char) != 0) {
            return 1;
        }
    }
    return 0;
}
fn main() -> i32 {
    var lit: str = "main";
    var p: ptr const c_char = null;
    unsafe {
        p = raw_ptr(lit) as ptr const c_char;
    }
    if (foo(p) != 0) {
        abort();
    }
    return 0;
}
