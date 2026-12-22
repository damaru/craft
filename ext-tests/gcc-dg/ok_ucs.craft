// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/ucs.c
// tags: portable needs-cpp c99
// c-note: dg-do compile with -pedantic-errors: #define shadowing of type keywords, the WCHAR_MAX #if ladder, and INT_MAX comparisons resolved by hand (all checks pass trivially on a 32-bit wchar_t). Valid UCNs translated form-for-form (wchar_t as c_int); the dg-error/incomplete/surrogate/out-of-range UCNs (\ubad, \U1234[, \u000x, \u0025, \uD800, \U0000DFFF, \U00110000) dropped, intent preserved here.
fn foo() -> void {
    var c: i32 = 0;
    c = ('$' as i32);
    c = ('@' as i32);
    c = 160;
    c = ('`' as i32);
}
