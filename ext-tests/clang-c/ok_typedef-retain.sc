// source: refs/rust/src/llvm-project/clang/test/Sema/typedef-retain.c
// tags: sema
// review: ok
// c-note: upstream has three expected-errors. (1) test1/test2 assign a
// `float4` (float x4 vector) to an `int4` lvalue: SafeC has no vector types,
// so each lane is an `f32`/`i32` parameter and the lane assignment is written
// well formed (`result0 = float0 as i32`, with the float-to-int cast being
// the C conversion the diagnostic was about). (2) test3: `typedef int a[5]`,
// `typedef const a b`, then `r[0] = 10` on a `const int[5]` errors. A const
// array initializer is E601 and a const struct/array local does not lower,
// so `r` is a plain `var [5]i32`; the read-only assignment in upstream
// becomes a normal write here. (3) test4 assigns through a `const a`
// parameter: assigning to a param is E003, so the function computes and
// returns the new element instead of writing `y[0]`. All three functions are
// called from main, added for the run-mode area, which checks the lane
// conversion (3.0 -> 3), the array write and the returned element.
fn test1(f0: f32, f1: f32, f2: f32, f3: f32, r0: i32, idx: i32) -> i32 {
    var out: i32 = r0;
    var f: f32 = f0 + f1 + f2 + f3;
    if (idx == 0) {
        out = f0 as i32;
    }
    var recv: i32 = out;
    var sink: f32 = f;
    recv = recv + (sink as i32) - (sink as i32);
    return recv;
}

fn test2(f0: f32, f1: f32, f2: f32, f3: f32, r0: i32, idx: i32) -> i32 {
    return test1(f0, f1, f2, f3, r0, idx);
}

fn test3() -> i32 {
    var r: [5]i32 = [0, 0, 0, 0, 0];
    r[0] = 10;
    return r[0];
}

fn test4(y0: i32) -> i32 {
    var v: i32 = y0;
    if (v == 0) {
        v = 10;
    }
    return v;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (test1(3.0, 0.0, 0.0, 0.0, 0, 0) != 3) { bad += 1; }
    if (test2(4.0, 0.0, 0.0, 0.0, 0, 0) != 4) { bad += 1; }
    if (test3() != 10) { bad += 1; }
    if (test4(0) != 10) { bad += 1; }
    return bad;
}
