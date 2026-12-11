// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/miss-7.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile -Wsuggest-attribute=format; tests that a
// c-note: string-literal or file-scope-constant format does not make
// c-note: foo a format-attribute candidate, while bar's
// c-note: parameter format does (the one dg-warning). #include
// c-note: "format.h" is hand-resolved (only vsnprintf used), va_list
// c-note: becomes ptr void (the corpus spelling,
// c-note: ok_c90-printf-3.sc), and unsigned becomes c_uint, widened
// c-note: to usize for vsnprintf's size_t parameter. The (void)&n
// c-note: statements have no SafeC spelling and are dropped. C's
// c-note: const char format[] = "%i"; becomes a var (an item-level
// c-note: const array initializer hits E601), passed as raw_ptr(format)
// c-note: as ptr const c_char; the literal "%i" argument is kept
// c-note: inline as in ok_c90-scanf-4.sc. main is added (no main in C).
extern "C" {
    fn vsnprintf(s: ptr c_char, n: usize, fmt: ptr const c_char, ap: ptr void) -> c_int;
}
var format: [3]c_char = [37, 105, 0];
fn foo(d: ptr c_char, n: c_uint, va: ptr void) -> void {
    var r1: c_int = vsnprintf(d, n as usize, "%i", va);
    var r2: c_int = vsnprintf(d, n as usize, raw_ptr(format) as ptr const c_char, va);
    return;
}
fn bar(d: ptr c_char, n: c_uint, f: ptr const c_char, va: ptr void) -> void {
    var r1: c_int = vsnprintf(d, n as usize, f, va);
    return;
}
fn main() -> i32 {
    return 0;
}
