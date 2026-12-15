// expect: E000 line 14
// expect: E000 line 18
// flags: -I tests/cinclude/inc -I compiler/tests/cinclude/inc
// q: Q67
// Q67: a function-like C macro (`CINC_FUNC`) is not translated.  Naming it
// at a use site is the codeless E000 "C macro 'CINC_FUNC' in header
// 'macros.h' has no SafeC translation (Q67); write a libsafec wrapper
// function and call it instead", whether unqualified or through the
// `cinclude` qualifier.
use m = cinclude("macros.h");
cinclude("macros.h");

fn unqualified() -> c_int {
    return CINC_FUNC(1);
}

fn qualified() -> c_int {
    return m.CINC_FUNC(1);
}
