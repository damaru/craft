// source: refs/rust/src/llvm-project/clang/test/Sema/va_arg_x86_64.c
// tags: sema x86-64
// review: ok
// c-note: expected-no-diagnostics upstream. SafeC has no va_list, no
// __builtin_va_arg, no variadic definitions and no ptr parameters that
// lower, so va_list becomes i32, ... is dropped, char* becomes i32 (str has
// no ==/length/lowering as a descriptor here), and __builtin_va_arg becomes
// a stub va_arg(lst, ty) -> i32 (ty char* encoded 1, int encoded 2).
// foo(fmt, ap) keeps its (i32,i32)->i32 shape and returns va_arg(ap, 1).
// f's function-pointer parameter g(char**,int)->char* keeps its name with
// the lowered signature (i32,i32)->i32; its call s = g(p, va_arg(v,int))
// becomes s = g(0, va_arg(v, 2)) with p/v as i32 0 descriptors, and the
// char* return assigned to s as i32. main added for run mode (C test has
// none): it calls a (i32,i32)->i32 callback returning a+b, checks foo and f
// return their stub sums, and returns bad (0 when all match).
fn va_arg(lst: i32, ty: i32) -> i32 {
    return lst + ty;
}

fn foo(fmt: i32, ap: i32) -> i32 {
    return va_arg(ap, 1);
}

fn f(g: (i32, i32) -> i32, p: i32) -> i32 {
    var s: i32 = 0;
    var v: i32 = 0;
    s = g(p, va_arg(v, 2));
    return s;
}

fn addcb(a: i32, b: i32) -> i32 {
    return a + b;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (foo(9, 0) != 1) { bad += 1; }
    if (f(addcb, 7) != 9) { bad += 1; }
    return bad;
}
