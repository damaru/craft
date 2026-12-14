// source: refs/rust/src/llvm-project/clang/test/Sema/stmtexpr-init.c
// tags: sema
// review: fixed E401 migration: 1 access to var global `z_se` wrapped in the statement form `unsafe { ... }`; kept mutable
// c-note: upstream is a 3-site -verify file for GNU statement
// expressions in initializers: file-scope `static int *z[1] = {({
// static int _x=70; &_x; })}` expected-error (statement expression
// not allowed at file scope), function-local `int *x[1] = {({ static
// int _x=10; &_x; })}` expected-no-error, and function-local static
// `static int *y[1] = {({ static int _x=20; &_x; })}` expected-error
// (initializer element is not a compile-time constant). SafeC has no
// statement expressions and no ptr globals/locals lowering (local/
// global ptr and most derefs do not lower, use integers), so each
// site becomes its well-formed encoding keeping shape: z becomes an
// item-level [1]i32 array var holding the _x value 70 (the
// file-scope expected-error form made well formed at item level),
// T1 becomes a fn with local [1]i32 arrays x holding 10 and y holding
// 20 (y is a plain local var, not static-const, since const array
// initializer is E601 and item-level ptr init does not lower; the
// static-y expected-error diagnostic drops, shape kept). The inner
// static _x values are the array elements. main added (C has none)
// checking z==70, x==10, y==20 via T1's returned sum.
var z_se: [1]i32 = [70];

fn T1_se() -> i32 {
    var x: [1]i32 = [10];
    var y: [1]i32 = [20];
    return x[0] + y[0];
}

fn main() -> i32 {
    var bad: i32 = 0;
    unsafe { if (z_se[0] != 70) { bad += 1; } }
    if (T1_se() != 30) { bad += 1; }
    return bad;
}
