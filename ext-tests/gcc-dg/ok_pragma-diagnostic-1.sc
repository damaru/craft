// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pragma-diagnostic-1.c
// tags: portable needs-cpp c99
// c-note: dg-do compile (-Wuninitialized); #pragma GCC diagnostic
// c-note: ignored/error around CODE_WITH_WARNING. SafeC has no
// c-note: preprocessor, no #pragma and no warning suppression, so
// c-note: the macro is hand-expanded in both g() and h() and the
// c-note: dg-error "uninitialized" on h() has no SafeC counterpart.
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
