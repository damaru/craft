// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/attr-4.c
// tags: portable needs-cpp c99 needs-libc
// c-note: dg-do compile -std=gnu99 -Wformat; tests __attribute__ in
// prefix position (before the return type, after it but before the
// declarator, on a later declarator of a comma list, and combined with
// a noreturn attribute on the first declarator). #define
// DONT_GNU_PROTOTYPE and #include "format.h" are hand-resolved (no
// SafeC preprocessor); __attribute__((format(...))) and
// __attribute__((noreturn)) have no SafeC equivalent and are dropped,
// leaving plain extern "C" declarations
// (ptr const c_char, ...) -> void for tformatprintf0..3, including
// the comma-separated extern declarations of foo and bar reduced to
// their own plain fns. baz's calls are kept form-for-form; every "%"
// call carries a dg-warning "format" diagnostic in C and drops with
// the attribute. C int*/double params become ptr i32 passthrough
// and f64.
extern "C" {
    fn tformatprintf0(fmt: ptr const c_char, ...) -> void;
    fn tformatprintf1(fmt: ptr const c_char, ...) -> void;
    fn foo() -> void;
    fn tformatprintf2(fmt: ptr const c_char, ...) -> void;
    fn bar() -> void;
    fn tformatprintf3(fmt: ptr const c_char, ...) -> void;
}
fn baz(i: i32, ip: ptr i32, d: f64) -> void {
    tformatprintf0("%d", i);
    tformatprintf0("%");
    tformatprintf1("%d", i);
    tformatprintf1("%");
    tformatprintf2("%d", i);
    tformatprintf2("%");
    tformatprintf3("%d", i);
    tformatprintf3("%");
}
