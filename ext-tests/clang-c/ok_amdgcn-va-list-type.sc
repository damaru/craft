// source: refs/rust/src/llvm-project/clang/test/Sema/amdgcn-va-list-type.c
// tags: sema
// review: ok
// c-note: expected-no-diagnostics upstream: on amdgcn `va_list` is just
// `char *`, so `va_start`/`va_end` accept it. SafeC has no `va_list`, no
// variadic function type and no `__builtin_va_start`/`__builtin_va_end`, so
// the variadic `...` and the two builtins are dropped and the parameter is the
// plain `ptr const c_char` it is on this target. main is added for the run-mode
// area.
fn foo(f: ptr const c_char) -> void {
    var r: i32 = 0;
    var args: i32 = 0;
    r += args;
}

fn main() -> i32 {
    return 0;
}
