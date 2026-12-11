// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/mi6.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile; tests that headers whose leading #if uses
// c-note: macros are not given the multiple-include optimization.
// c-note: SafeC has no preprocessor, so the includes are hand-expanded:
// c-note: at file scope guard/NOT_DEFINED/NOT/DEFINED/EMPTYL/EMPTYR all
// c-note: make mi6a.h..mi6e.h take no branch (VAR is undefined), and
// c-note: inside main, after the redefinitions to 1 ||, || 1, empty, 0
// c-note: and 1 and #define VAR five, every header's #if is true and
// c-note: #ifdef VAR passes, so each of the five headers expands to
// c-note: five++. The five increments are written out in place.
// abort() is declared extern "C" (as in ok_19990407-1.sc).
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var five: c_uint = 0;
    five += 1;
    five += 1;
    five += 1;
    five += 1;
    five += 1;
    if (five != 5) {
        abort();
    }
    return 0;
}
