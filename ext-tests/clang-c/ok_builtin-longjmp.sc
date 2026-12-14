// source: refs/rust/src/llvm-project/clang/test/Sema/builtin-longjmp.c
// tags: sema
// review: fixed E401 migration: 1 read-only global `buf` became const
// c-note: upstream is -emit-llvm + FileCheck on six targets, and
// -emit-llvm-only -verify on four targets where __builtin_longjmp /
// __builtin_setjmp carry the expected-error "not supported for the current
// target". An ok_ test must check clean, so the two builtins become stub fns:
// builtin_longjmp(buf, 1) -> void (returns normally) and builtin_setjmp(buf)
// -> i32 returning 1 (the C code calls f() when it is zero). The jmp_buf
// typedef (void*) becomes an i32 handle (pointers do not lower) and the
// file-scope `jmp_buf buf;` becomes a var initialised to 0. The FileCheck IR
// expectations (llvm.eh.sjlj.longjmp / setjmp) and the per-target RUN lines
// have no SafeC equivalent. `f` is kept as a stub returning 0. main is added
// and calls do_jump / do_setjmp; main returns f's value.
const buf: i32 = 0;

fn builtin_longjmp(b: i32, v: i32) -> void { }

fn builtin_setjmp(b: i32) -> i32 { return 1; }

fn f() -> i32 { return 0; }

fn do_jump() -> void {
    builtin_longjmp(buf, 1);
}

fn do_setjmp() -> i32 {
    if (builtin_setjmp(buf) == 0) {
        return f();
    }
    return 0;
}

fn main() -> i32 {
    do_jump();
    return do_setjmp();
}
