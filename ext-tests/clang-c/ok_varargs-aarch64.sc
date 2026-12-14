// source: refs/rust/src/llvm-project/clang/test/Sema/varargs-aarch64.c
// tags: sema aarch64
// review: ok
// c-note: upstream expects errors: f1 (System V) using
// __builtin_ms_va_start(ap,a) "'__builtin_ms_va_start' used in System V ABI
// function", and ms_abi f2 using __builtin_va_start(ap,a) "'va_start' used
// in Win64 ABI function". SafeC has no va_list, no __builtin_ms_va_*/__builtin_va_*
// builtins, no ABI attributes and no variadic definitions, so va_list becomes
// i32, ... is dropped, f1/f2 keep their (i32)->i32 shapes (returning their
// summed stub results instead of void), and the two builtins become stubs
// ms_va_start(lst,anchor) and va_start(lst,anchor), each returning
// lst+anchor; the error calls are made well formed by the matching arity.
// main is added for run mode (C test has none) and returns bad==0 iff both
// functions return their stub sums (f1(10)=10+0+10=20, f2(20)=20+0+20=40).
fn ms_va_start(lst: i32, anchor: i32) -> i32 {
    return lst + anchor;
}

fn va_start(lst: i32, anchor: i32) -> i32 {
    return lst + anchor;
}

fn f1(a: i32) -> i32 {
    var ap: i32 = 0;
    var r: i32 = 0;
    r += ms_va_start(ap, a);
    r += ap;
    r += a;
    return r;
}

fn f2(a: i32) -> i32 {
    var ap: i32 = 0;
    var r: i32 = 0;
    r += va_start(ap, a);
    r += ap;
    r += a;
    return r;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (f1(10) != 20) { bad += 1; }
    if (f2(20) != 40) { bad += 1; }
    return bad;
}
