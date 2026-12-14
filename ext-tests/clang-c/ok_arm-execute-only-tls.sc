// source: refs/rust/src/llvm-project/clang/test/Sema/arm-execute-only-tls.c
// tags: sema aarch64
// review: fixed E401 migration: 1 access wrapped in the statement form `unsafe { ... }`; var global `t` kept mutable
// c-note: the default RUN (arm-none-eabi, no +execute-only) expects no
// diagnostics for `_Thread_local int t;`; the +execute-only RUN expects an
// error because thread-local storage needs constant pools. SafeC has no
// _Thread_local storage class, so the thread-local qualification is dropped and
// t is a plain file-scope i32 (the execute-only error is not modelled). main is
// added for the run-mode area.
var t: i32 = 0;

fn main() -> i32 {
    unsafe { t = 1; }
    return 0;
}
