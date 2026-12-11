// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr61854-5.c
// tags: portable needs-cpp c89 needs-libc
// c-note: dg-do run -std=c89; hand-resolved macros: h(x) is #x
// c-note: (stringify), s(x) is h(x), foo is //. So s(foo) stringifies
// c-note: the expansion of foo, "//", and is compared (3 bytes)
// c-note: against the literal "//". The stringify result is written
// c-note: out as a bound str const (raw_ptr of a string literal needs
// c-note: a place, E306); __builtin_memcmp is declared directly as
// c-note: memcmp from string.h with the usual str->ptr const c_char
// c-note: spelling, and __builtin_abort() becomes abort().
extern "C" {
    fn memcmp(a: ptr const c_char, b: ptr const c_char, n: usize) -> c_int;
    fn abort() -> void;
}
const s_foo: str = "//";
const lit: str = "//";
const n3: usize = 3;
fn main() -> i32 {
    if (memcmp(raw_ptr(s_foo) as ptr const c_char, raw_ptr(lit) as ptr const c_char, n3) != 0) {
        abort();
    }
    return 0;
}
