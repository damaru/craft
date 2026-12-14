// source: refs/rust/src/llvm-project/clang/test/Parser/typeof.c
// tags: parser
// review: ok
// c-note: upstream is a -verify parser test: most lines are expected-errors
// for combining `typeof` with other type specifiers, and the accepted lines
// are `typeof(TInt) anInt`, `typeof(const int) aci = 0`,
// `const typeof(*pi) aConstInt = 0` and `__typeof__(a) (*f)(__typeof__(b))`.
// SafeC has no `typeof`, so each accepted line is written with the resolved
// type: TInt is `i32`, `typeof(const int)` is `i32`, `typeof(*pi)` is `i32`
// (pi is an `i32` descriptor, not a ptr, since ptr locals do not lower), and
// in test2 `__typeof__(a)` is `i32` and `__typeof__(b)` is `c_short`, giving
// the fn-pointer `var f: (c_short) -> i32`. The error lines are dropped: an
// ok_ file must check clean and cannot reproduce multi-specifier errors.
// `static void test` returns i32 instead so main can sum its results. main
// is added for the run-mode area.
fn sz_of_b(v: c_short) -> i32 {
    return v as i32;
}

fn test_fn() -> i32 {
    var an_int: i32 = 0;
    var aci: i32 = 0;
    var a_const_int: i32 = 0;
    var xx: i32 = 3;
    var i: i32 = 4;
    var two: c_short = 2;
    var f: (c_short) -> i32 = sz_of_b;
    var r: i32 = f(two);
    return an_int + aci + a_const_int + xx + i + r;
}

fn test2() -> i32 {
    var a: i32 = 5;
    var b: c_short = 2;
    var f: (c_short) -> i32 = sz_of_b;
    var r: i32 = f(b);
    return a + r;
}

fn main() -> i32 {
    return test_fn() - 9 + test2() - 7;
}
