// source: refs/rust/src/llvm-project/clang/test/Sema/varargs-win64.c
// tags: sema win64
// review: ok
// c-note: upstream expects an error in sysv_abi foo(int a, ...):
// __builtin_va_start(ap,a) "'va_start' used in System V ABI function".
// SafeC has no va_list, no __builtin_va_start, no ABI attributes and no
// variadic definitions, so va_list becomes i32, ... is dropped, foo keeps
// its (i32)->i32 shape (returning its summed stub result instead of void),
// and __builtin_va_start becomes a stub va_start(lst,anchor) returning
// lst+anchor; the error call is made well formed by the matching arity.
// main is added for run mode (C test has none) and returns bad==0 iff
// foo(10) returns 10+0+10=20.
fn va_start(lst: i32, anchor: i32) -> i32 {
    return lst + anchor;
}

fn foo(a: i32) -> i32 {
    var ap: i32 = 0;
    var r: i32 = 0;
    r += va_start(ap, a);
    r += ap;
    r += a;
    return r;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (foo(10) != 20) { bad += 1; }
    return bad;
}
