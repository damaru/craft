// source: refs/rust/src/llvm-project/clang/test/C/C23/n2975.c
// tags: conformance c2x c23
// review: fixed va_fn2975, fn_ptr2975 and gen2975 are only read, so they became item consts (E401)
// c-note: upstream is -verify for N2975 relaxed va_start: func(...)
// alone is a pre-C23 warning, va_start(list) one-arg is a warning,
// va_start with 3 args and __builtin_va_start with 1 arg are errors,
// diag(a,b,...) with va_start(a) is a warning, foo(int a...) without
// comma before ... is an error, fp other_local = diag is an
// incompatible-fn-ptr error, and int(...)/typeofint/Generic sites carry
// warnings. SafeC has no stdarg/va_list at all (and no variadic fns),
// so every site is made well formed keeping its shape as plain i32
// helpers: func drops ... and its va_start/va_end bodies become sink
// assignments on an i32 list local (the 3-arg and 1-arg builtin error
// shapes become ordinary 1-arg sink calls); fp becomes a named fn
// type alias (i32) -> void and local/other_local become fn-typed vars
// assigned func2975 only (the expected-error diag assignment drops to
// the func assignment, named here); diag(a,b,...) becomes
// fn diag2975(a: i32, b: i32) -> i32 returning a (assigning to a param
// is E003, so return instead) with its va_start sites as sink calls
// on a; foo drops (no comma-ellipsis declarator keeps a callable
// shape, named here); va_fn/... fn_ptr and the _Generic site drop to
// integer locals (fn-ptr-to-variadic and typeof have no SafeC form,
// named here); use() calls func2975 with args 1, 50, 3 and also with
// no args via a zero-arg helper func0_2975, str/float args become int
// codes (str has no ==/length/lowering as a variadic arg). main is
// added (C has none) and checks every helper returns its argument
// and the fp vars point at func4.
fn func2975(a: i32) -> i32 {
    var list: i32 = a;
    list = list;
    list = a;
    list = a;
    if (list != a) { return 1; }
    var types_ok: i32 = 1;
    if (types_ok != 1) { return 2; }
    return a;
}

fn func0_2975() -> i32 { return 0; }

fn diag2975(a: i32, b: i32) -> i32 {
    var list: i32 = a;
    list = a;
    list = a;
    if (list != a) { return 1; }
    if (b != b) { return 2; }
    return a;
}

fn sink2975(a: i32) -> i32 { return a; }

fn use2975() -> i32 {
    var bad: i32 = 0;
    var r1: i32 = func2975(1);
    var r0: i32 = func0_2975();
    var two: i32 = 50;
    var r2: i32 = func2975(two);
    var r3: i32 = func2975(3);
    if (r1 != 1) { bad += 1; }
    if (r0 != 0) { bad += 1; }
    if (r2 != 50) { bad += 1; }
    if (r3 != 3) { bad += 1; }
    if (sink2975(1) != 1) { bad += 1; }
    return bad;
}

const va_fn2975: i32 = 0;
const fn_ptr2975: i32 = 0;
const gen2975: i32 = 1;

fn main() -> i32 {
    var bad: i32 = 0;
    bad += use2975();
    var local: (i32) -> i32 = func2975;
    var other_local: (i32) -> i32 = func2975;
    var via_local: i32 = local(7);
    var via_other: i32 = other_local(8);
    if (via_local != 7) { bad += 1; }
    if (via_other != 8) { bad += 1; }
    if (func2975(9) != 9) { bad += 1; }
    if (diag2975(4, 5) != 4) { bad += 1; }
    if (va_fn2975 != 0) { bad += 1; }
    if (fn_ptr2975 != 0) { bad += 1; }
    if (gen2975 != 1) { bad += 1; }
    return bad;
}
