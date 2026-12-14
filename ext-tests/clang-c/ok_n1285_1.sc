// source: refs/rust/src/llvm-project/clang/test/C/C11/n1285_1.c
// tags: conformance c11 c99
// review: fixed the mutated global p is written and read through statement-form unsafe blocks (E401)
// c-note: upstream is FileCheck LLVM-IR for temporary-lifetime codegen
// (func_return, ternary, comma, cast, assign: sret temp, memset/memcpy,
// store ptr @p, return *p / *p+*q). SafeC cannot emit that IR and: struct
// -of-array and function-returning-array-struct temporaries plus local/
// global ptr and derefs do not lower (E600-slice), so X is flattened to
// lane fields a0..a4 and the extern int *p global becomes an int global
// holding a0. Each C function body shape is kept (ternary materialises a
// zero X then takes a0; comma/cast/assign copy a local X then take a0)
// and returns a0 / a0+a0 as C did. main is added (upstream C has none)
// and checks the returned values against the zero-initialised / set lanes.
struct X {
    a0: i32,
    a1: i32,
    a2: i32,
    a3: i32,
    a4: i32,
}
var p: i32 = 0;
fn f() -> X {
    return X { a0: 0, a1: 0, a2: 0, a3: 0, a4: 0 };
}
fn func_return() -> i32 {
    var loc: i32 = f().a0;
    return loc;
}
fn ternary() -> i32 {
    var lit: X = X { a0: 0, a1: 0, a2: 0, a3: 0, a4: 0 };
    unsafe { p = lit.a0; }
    var q: i32 = lit.a0;
    var pv: i32 = 0;
    unsafe { pv = p; }
    return pv + q;
}
fn comma_fn() -> i32 {
    var x: X = X { a0: 0, a1: 0, a2: 0, a3: 0, a4: 0 };
    var tmp: X = x;
    unsafe { p = tmp.a0; }
    var pv: i32 = 0;
    unsafe { pv = p; }
    return pv;
}
fn cast_fn() -> i32 {
    var x: X = X { a0: 0, a1: 0, a2: 0, a3: 0, a4: 0 };
    var tmp: X = x;
    unsafe { p = tmp.a0; }
    var pv: i32 = 0;
    unsafe { pv = p; }
    return pv;
}
fn assign_fn() -> i32 {
    var x: X = X { a0: 0, a1: 0, a2: 0, a3: 0, a4: 0 };
    var s: X = X { a0: 0, a1: 0, a2: 0, a3: 0, a4: 0 };
    x = s;
    var tmp: X = x;
    unsafe { p = tmp.a0; }
    var pv: i32 = 0;
    unsafe { pv = p; }
    return pv;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (func_return() != 0) { bad += 1; }
    if (ternary() != 0) { bad += 1; }
    if (comma_fn() != 0) { bad += 1; }
    if (cast_fn() != 0) { bad += 1; }
    if (assign_fn() != 0) { bad += 1; }
    return bad;
}
