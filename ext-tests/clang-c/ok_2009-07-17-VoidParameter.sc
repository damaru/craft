// source: refs/rust/src/llvm-project/clang/test/Sema/2009-07-17-VoidParameter.c
// tags: sema
// review: fixed E401 migration: 2 accesses wrapped in the statement form `unsafe { ... }`; var global `func_ptr` kept mutable
// c-note: upstream expects "argument may not have 'void' type" for a function
// pointer whose parameter is a typedef of void. SafeC's void parameter is
// rejected the same way by the checker, so an ok_ test cannot keep it; the
// typedef and the function-pointer variable are kept with the parameter as
// i32, and main is added for the run-mode area.
type vt = void;

var func_ptr: (i32) -> void = null_fn;

fn null_fn(x: i32) -> void {}

fn main() -> i32 {
    unsafe { func_ptr = null_fn; }
    unsafe { func_ptr(0); }
    return 0;
}
