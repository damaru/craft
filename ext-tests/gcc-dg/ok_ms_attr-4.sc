// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_attr-4.c
// tags: portable needs-cpp c99 needs-libc
// c-note: dg-do compile -std=gnu99 -Wformat; tests
// c-note: __attribute__((format(ms_printf, 1, 2))) in prefix
// c-note: positions (before the return type, after it but before
// c-note: the declarator, on a later declarator of a comma list,
// c-note: and combined with a noreturn attribute on the first
// c-note: declarator). #define USE_SYSTEM_FORMATS and
// c-note: #include "format.h" are hand-resolved (no SafeC
// c-note: preprocessor); the attributes have no SafeC equivalent
// c-note: and are dropped, leaving plain extern "C" declarations
// c-note: (ptr const c_char, ...) -> void for tformatprintf0..3,
// c-note: including the comma-separated extern declarations of foo
// c-note: and bar reduced to their own plain fns. baz's calls are
// c-note: kept form-for-form; every "%" call carries a dg-warning
// c-note: "format" in C and drops with the attribute. C int*/double
// c-note: params become ptr i32 passthrough and f64.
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
    return;
}
fn main() -> i32 {
    return 0;
}
