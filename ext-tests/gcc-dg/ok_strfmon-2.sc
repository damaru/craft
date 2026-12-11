// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/strfmon-2.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile (-std=gnu99 -Wformat); single call with "%="
// c-note: warns "missing fill character at end". SafeC has no
// c-note: preprocessor, no format checker and no long double, so
// c-note: #include "format.h" is hand-resolved to strfmon's prototype
// c-note: (ssize_t -> isize, char * -> ptr c_char, size_t -> usize),
// c-note: the format literal is bound in a named const str (raw_ptr
// c-note: of a literal needs a place, E306) and passed as
// c-note: raw_ptr(s) as ptr const c_char; SafeC does not validate
// c-note: format strings, so the warned call type-checks as written.
// foo becomes a SafeC fn (no main in C, none added).
extern "C" {
    fn strfmon(s: ptr c_char, m: usize, fmt: ptr const c_char, ...) -> isize;
}
const f_eq: str = "%=";
fn foo(s: ptr c_char, m: usize) -> void {
    strfmon(s, m, raw_ptr(f_eq) as ptr const c_char);
    return;
}
