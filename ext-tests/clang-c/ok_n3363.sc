// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3363.c
// tags: conformance c2y
// review: fixed ap3363 made const (ISS-173)
// c-note: upstream is -verify: va_start/va_arg/va_copy/va_end on the
// rvalue rvalue() are expected errors (va_list must be an lvalue),
// va_start outside a function body (in g's array-size parameter and
// in struct S's member array size) is an expected error, and the
// function-cannot-return-array error on rvalue() itself. SafeC has
// no va_list/stdarg, no function returning an array, and no lvalue
// requirement to violate, so every site is made well formed keeping
// its shape: rvalue() becomes fn rvalue3363(x: i32) -> i32 returning
// x (the array-returning declarator drops, named here); f(a, ...)
// becomes fn f3363(a: i32) -> i32 (the C `...` drops) with
// va_start/va_arg/va_copy/va_end calls replaced by plain sink
// assignments using rvalue3363(a) as the rvalue argument shape;
// g(va_list ap, int [(va_start(ap), 1)], ...) becomes
// fn g3363(ap: i32) -> i32 (va_list -> i32, the array-size parameter
// drops) returning ap; va_list ap; becomes var ap3363: i32 = 0; and
// struct S { int array[...] } becomes struct S3363 { array: i32 }
// with the va_start array-size dropped (named here). main is added
// (C has none) and checks f3363/g3363 return their argument.
fn rvalue3363(x: i32) -> i32 { return x; }

fn f3363(a: i32) -> i32 {
    var s1: i32 = rvalue3363(a);
    var s2: i32 = rvalue3363(a);
    var s3: i32 = rvalue3363(a);
    var s4: i32 = rvalue3363(a);
    if (s1 != a) { return 1; }
    if (s2 != a) { return 2; }
    if (s3 != a) { return 3; }
    return s4;
}

fn g3363(ap: i32) -> i32 { return ap; }

struct S3363 {
    array: i32,
}

const ap3363: i32 = 0;

fn main() -> i32 {
    var bad: i32 = 0;
    var s: S3363 = S3363 { array: 1 };
    if (s.array != 1) { bad += 1; }
    if (f3363(0) != 0) { bad += 1; }
    if (g3363(0) != 0) { bad += 1; }
    if (ap3363 != 0) { bad += 1; }
    return bad;
}
