// source: refs/rust/src/llvm-project/clang/test/Sema/varargs-x86-32.c
// tags: sema x86
// review: ok
// c-note: upstream expects an error in foo(int a, ...):
// __builtin_ms_va_start((void *)0, a) "this builtin is only available on
// x86-64 and aarch64 targets". SafeC has no va_list, no __builtin_ms_va_start
// and no variadic definitions, so va_list becomes i32, ... is dropped, the
// (void*)0 list argument becomes i32 0 (pointers/null-to-ptr-param do not
// lower), foo keeps its (i32)->i32 shape returning its summed stub result,
// and the builtin becomes a stub ms_va_start(lst,anchor) returning
// lst+anchor; the error call is made well formed by the matching arity.
// main is added for run mode (C test has none) and returns bad==0 iff
// foo(10) returns 0+10 + 0 + 10 = 20.
fn ms_va_start(lst: i32, anchor: i32) -> i32 {
    return lst + anchor;
}

fn foo(a: i32) -> i32 {
    var r: i32 = 0;
    r += ms_va_start(0, a);
    r += 0;
    r += a;
    return r;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (foo(10) != 20) { bad += 1; }
    return bad;
}
