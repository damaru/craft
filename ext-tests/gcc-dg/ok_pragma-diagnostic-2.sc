// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pragma-diagnostic-2.c
// tags: portable needs-cpp c99
// c-note: dg-do compile (-Wuninitialized -ftrack-macro-expansion=2);
// c-note: #pragma GCC diagnostic ignored/error around
// c-note: CODE_WITH_WARNING. SafeC has no preprocessor, no #pragma and
// c-note: no warning suppression or macro-expansion tracking, so the
// c-note: macro is hand-expanded in both g() and h() and the
// c-note: dg-error/dg-message checks have no SafeC counterpart.
// c-note: Uninitialised C `a` becomes a zero-initialised var. f is a
// c-note: hand-written extern "C". main added (compile-only file).
extern "C" {
    fn f(a: c_uint) -> void;
}
fn g() -> void {
    var a: c_uint = 0;
    f(a);
}
fn h() -> void {
    var a: c_uint = 0;
    f(a);
}
fn main() -> i32 {
    return 0;
}
