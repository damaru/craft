// source: refs/rust/src/llvm-project/clang/test/Sema/constexpr-member-access.c
// tags: sema c23
// review: ok
// c-note: upstream is -verify c23: constexpr struct S2 V1 member access
// asserted with _Static_assert, plus three expected-error arms (V1.g double
// as array size, V1.h=-1 negative size, P1->b via pointer in _Static_assert).
// An ok_ test must check clean, so the error arms are dropped and the valid
// asserts become runtime checks in gh178349. Known gaps: explicit enum
// discriminants dropped by emitter (E_A=0/E_B=1 -> implicit 0/1, same values
// here); enum-typed field fails (field / i32, so S2.e is i32 holding E_B);
// bool locals do not lower (c field i32 0/1); item-level str/aggregate
// globals: V1/V2 are built inside gh178349 as locals instead of item-level
// constexpr (const array initializer is E601); main added (none upstream).
// comptime_if keeps its predicate on i32 0/1 (V2.a==5 is truthy -> on_true).
enum E { E_A, E_B }

union U { a: i32, b: i32 }

struct S1 { a: i32 }

struct S2 { a: i32, b: i32, c: i32, d: i32, e: i32, f: S1, g: f64, h: i32 }

fn comptime_if(pred: i32, on_true: i32, on_false: i32) -> i32 {
    if (pred != 0) { return on_true; }
    return on_false;
}

fn gh178349() -> i32 { unsafe {
    var v1: S2 = S2 { a: 0, b: 1, c: 1, d: 99, e: E.E_B as i32, f: S1 { a: 3 }, g: 1.0, h: -1 };
    var v2: U = U { a: 5 };
    var v3: i32 = v1.f.a;
    var v4: i32 = 6;
    var bad: i32 = 0;
    if (comptime_if(v1.a, 1, 0) != 0) { bad += 1; }
    if (comptime_if(v1.a, 0, 1) != 1) { bad += 1; }
    if (comptime_if(v2.a, 1, 0) != 1) { bad += 1; }
    if (v1.c != 1) { bad += 1; }
    if (v1.d != 99) { bad += 1; }
    if (v1.e != E.E_B as i32) { bad += 1; }
    if (v1.f.a != 3) { bad += 1; }
    if (v2.a != 5) { bad += 1; }
    if (v3 != 3) { bad += 1; }
    if (v4 != 6) { bad += 1; }
    if (v1.b != 1) { bad += 1; }
    return bad;
} }

fn main() -> i32 {
    if (gh178349() != 0) { return 1; }
    return 0;
}
