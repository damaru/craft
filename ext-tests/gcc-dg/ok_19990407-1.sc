// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/19990407-1.c
// tags: portable c99 needs-libc needs-cpp
// c-note: cpplib regression: stringifying @foo via STR(@foo) must yield
// "@foo", not the buggy "@@foo". SafeC has no preprocessor, so the
// #define STR(x) #x stringification is resolved by hand: the initializer
// of a is the plain string literal "@foo", equal to b's. The two
// file-scope char * pointers are never re-assigned, so they become
// item-level const str values. strcmp and abort are declared locally in
// extern "C" style (the prelude c99.sc carries the same spellings); C's
// `if (strcmp (a, b))` becomes an explicit != 0 test, and str values are
// passed to ptr const c_char parameters as raw_ptr(s) as ptr const c_char.
// The test prints nothing and exits 0 when the strings match.
extern "C" {
    fn strcmp(a: ptr const c_char, b: ptr const c_char) -> c_int;
    fn abort() -> void;
}
const a: str = "@foo";
const b: str = "@foo";
fn main() -> i32 {
    if (strcmp(raw_ptr(a) as ptr const c_char, raw_ptr(b) as ptr const c_char) != 0) {
        abort();
    }
    return 0;
}