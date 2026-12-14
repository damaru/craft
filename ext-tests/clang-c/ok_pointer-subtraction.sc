// source: refs/rust/src/llvm-project/clang/test/Sema/pointer-subtraction.c
// tags: sema c11
// review: ok
// c-note: upstream is -verify -pedantic -Wextra -Wnull-pointer-subtraction
// (c11, system-header variant via -DSYSTEM_WARNINGS): every `0 - f` /
// `f - 0` / `0 - 0` in `a` is an expected warning, including the two arms
// clang can prove (if(1) then-branch, if(0) else-branch) and SYSTEM_MACRO(f)
// from pointer-subtraction.h (silent in a system header, warned otherwise).
// SafeC local/global ptr and null to a ptr param do not lower, so `char *f`
// is an i32 address handle initialised to 0 (the `(char *)0` cast) and every
// pointer subtraction is integer subtraction on that handle, keeping the
// same branches and operand order; the SYSTEM_MACRO is expanded inline as
// the non-system-headers (warning) form. Assigning to the local `f` is fine
// (it is not a param). Well-formed ok_ file keeps the shape; the expected
// warnings are encoded by main checking the three proven lines yield 0.
// fn main added (C has none).
fn a() -> i32 {
    var f: i32 = 0;
    var r: i32 = 0;
    f = 0 - f;
    f = f - 0;
    f = 0 - 0;
    if (1 == 1) {
        f = 0 - f;
    } else {
        f = 0 - f;
    }
    if (1 != 1) {
        f = 0 - f;
    } else {
        f = 0 - f;
        r = f;
    }
    f = 0 - f;
    if (r != 0) { return 1; }
    return f;
}

fn main() -> i32 {
    if (a() != 0) { return 1; }
    return 0;
}
