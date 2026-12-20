// source: refs/rust/src/llvm-project/clang/test/Sema/builtin-setjmp.c
// tags: sema
// review: fixed the c-note did not say why `use` is spelled use_jmp (use is a keyword)
// c-note: upstream runs six -D configurations of one file checking that
// clang knows setjmp/_setjmp as ReturnsTwice builtins on x86_64 and
// diagnoses a wrong-typed redeclaration (WRONG_JMP_BUF) or a missing
// declaration (ONLY_JMP_BUF, NO_SETJMP). Only the RIGHT_JMP_BUF /
// NO_JMP_BUF configurations are diagnostic-free, so the translation
// keeps that shape: jmp_buf is a long (c_long), setjmp is declared
// taking it (as an i32 stand-in parameter, since jmp_buf is an array
// type in C and SafeC has no array parameter here) and _setjmp keeps
// the mingw two-void* signature. The buffer argument 0 becomes the
// integer 0, which lowers as a plain extern call; the calls are never
// executed (the dead code is kept for shape -- `use` is a SafeC keyword,
// so the C function `use` is spelled `use_jmp`; `use_mingw` keeps its
// name), main is added for run mode, and the C++ parts are dropped.
extern "C" {
    fn setjmp(x: i32) -> i32;
    fn _setjmp(x: i32, y: i32) -> i32;
}

fn use_jmp() -> i32 { unsafe {
    return setjmp(0);
} }

fn use_mingw() -> i32 { unsafe {
    return _setjmp(0, 0);
} }

fn main() -> i32 {
    return 0;
}
