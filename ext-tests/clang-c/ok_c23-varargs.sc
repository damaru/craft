// source: refs/rust/src/llvm-project/clang/test/Sema/c23-varargs.c
// tags: sema c23
// review: ok
// c-note: upstream checks C23 __builtin_c23_va_start / va_start arity and
// last-parameter diagnostics in foo(int,int,...) and bar(int,int,...).
// SafeC has no va_list, no variadic definitions and no __builtin_c23_va_start,
// so `...` and the builtins are dropped: foo/bar become plain
// (i32,i32)->i32 functions (the last named parameter y is the va_start
// anchor in C), va_list becomes i32, and va_start becomes a stub fn taking
// (list, anchor). The seven call shapes upstream are kept, made well
// formed: the zero-argument call (expected-error "too few arguments")
// becomes va_start_none(); the ok 1-argument form va_start(list) becomes
// va_start(list, y) with the last parameter as anchor; the warning forms
// with a non-last anchor (0, x) keep those anchors; the too-many-arguments
// forms (list,0,1) and (list,y,y) (expected-error) become a separate
// (i32,i32,i32) stub va_start3. The duplicated matrix in bar (the
// <stdarg.h> macro half) repeats the same stubs. main is added (C test
// has none) and checks both functions return the summed stub results.
fn va_start(lst: i32, anchor: i32) -> i32 {
    return lst + anchor;
}

fn va_start_none() -> i32 {
    return 0;
}

fn va_start3(lst: i32, a: i32, b: i32) -> i32 {
    return lst + a + b;
}

fn foo(x: i32, y: i32) -> i32 {
    var lst: i32 = 10;
    var r: i32 = 0;
    r += va_start_none();
    r += va_start(lst, y);
    r += va_start(lst, 0);
    r += va_start(lst, x);
    r += va_start(lst, y);
    r += va_start3(lst, 0, 1);
    r += va_start3(lst, y, y);
    return r;
}

fn bar(x: i32, y: i32) -> i32 {
    var lst: i32 = 10;
    var r: i32 = 0;
    r += va_start_none();
    r += va_start(lst, y);
    r += va_start(lst, 0);
    r += va_start(lst, x);
    r += va_start(lst, y);
    r += va_start3(lst, 0, 1);
    r += va_start3(lst, y, y);
    return r;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (foo(3, 4) != 80) { bad += 1; }
    if (bar(3, 4) != 80) { bad += 1; }
    return bad;
}
