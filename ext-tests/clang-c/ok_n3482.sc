// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3482.c
// tags: conformance c2y
// review: fixed main now calls func(1) as the c-note claims, stale helper note rewritten
// c-note: upstream expects one error: va_start used in the non-variadic
// func(int a), now a constraint violation. SafeC has no va_list or
// va_start, so the error site is made well formed while keeping func's
// name and (int)->void shape: the va_list local and the
// va_start call drop, func copies its parameter into a local sink and
// returns it through func_ret (assigning to a param is E003, hence the
// copy), and main (added; C has none) calls func(1) and func_ret(1) and
// checks the copied value flows. The <stdarg.h> include drops with the
// varargs it declared.
fn func(a: i32) -> void {
    var sink: i32 = a;
    sink = sink;
}

fn main() -> i32 {
    var bad: i32 = 0;
    func(1);
    if (func_ret(1) != 1) { bad += 1; }
    return bad;
}

fn func_ret(a: i32) -> i32 {
    var sink: i32 = a;
    return sink;
}
