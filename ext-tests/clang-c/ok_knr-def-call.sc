// source: refs/rust/src/llvm-project/clang/test/Sema/knr-def-call.c
// tags: sema
// review: fixed f1 returns void again as in C, and main no longer invents a return value from it
// c-note: upstream is -verify for K&R definitions and calls with the wrong
// argument count (expected-warnings: K&R definition deprecated, too few /
// too many arguments, promoted float/short/double mismatches). An ok_ file
// must be well formed: every K&R definition becomes an ordinary typed SafeC
// definition (f0: four i32, f1: two i32, f2: one f64 -- the promoted double
// of the K&R float parameter, rindex: (i32, i32) -> i32 standing in for
// (char*, char) with the null char* return as 0, proto: (i32) -> void, func:
// (c_short) -> void), the attribute ((cdecl)) is dropped, and the wrong-arity
// calls become correct-arity calls (f0(1) -> f0(1,2,3,4), f1(1,2,3) ->
// f1(1,2)); the double->int conversion call proto(42.1) becomes proto(42).
// The f3 ternary `b ? f0 : f1` returning a function pointer is kept as an
// i32 discriminant (0/1) because a function returning a fn-pointer type
// emits invalid C ("expected identifier before ')'"). main is added (the C
// test has none).
fn f0(a: i32, b: i32, c: i32, d: i32) -> void {}
fn f1(a: i32, b: i32) -> void {}
fn f2(x: f64) -> void {}
fn rindex(s: i32, c: i32) -> i32 { return 0; }
fn proto(x: i32) -> i32 { return x; }
fn func(d: c_short) -> c_short { return d; }
fn t3(b: i32) -> i32 {
    if (b == 1) { return 0; }
    return 1;
}
fn main() -> i32 {
    f0(1, 2, 3, 4);
    f1(1, 2);
    var w: i32 = proto(42);
    var z: i32 = (w - 42) + rindex(0, 65);
    return z;
}
