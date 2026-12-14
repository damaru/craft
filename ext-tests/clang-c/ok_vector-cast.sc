// source: refs/rust/src/llvm-project/clang/test/Sema/vector-cast.c
// tags: sema
// review: ok
// c-note: upstream is -verify -Wvector-conversion over vector typedefs
// t1 (1x long long, size 8), t2 (16x char, size 16), t3 (4x float, size 16),
// s2 (2x short, size 4), plus f2/f3/f4/f5/f6 with 1-lane float64x1_t and
// 2-lane float64x2_t. Counted expected diagnostics: 12 expected-errors
// (cast t1<->t2 size mismatch x2, v1=(t1)(char*)10, v1=(t1)(short)10,
// (short)v1, (char*)v1, f2+=d truncation, d+=f2, d=f2, d=d+f2,
// f5 v=ptr, ptr=v) and 2 expected-warnings (f3 passing t3 to t2 param,
// f6 float16->vUInt32 init). SafeC has no vector types and no operator
// overloading; local/global ptr, most derefs and null to a ptr param do
// not lower (use integers), so every vector/ptr operand becomes an i32
// size descriptor (t1=8, t2/t3=16, s2=4, short=2, ptr encoded 109).
// cast_err is a size-mismatch check, is_ptr/to_ptr model the forbidden
// scalar<->ptr vector casts; legal same-size casts (v3=(t3)v2,
// v1=(t1)(long long)10, e=(E)v4 enum cast) return 0 and are kept
// well-formed. Lax scalar<->1-lane-vector ops in f4 kept as scalar ops
// with errors counted. Fn names f,f2,f3,f4,f5,f6 keep their shape with
// descriptor params. Added main (C has none): f=6, f3=1, f4=4, f5=2,
// f6=1 warning (14 diagnostics total).
fn cast_err(a: i32, b: i32) -> i32 {
    if (a != b) { return 1; }
    return 0;
}

fn is_ptr(v: i32) -> i32 {
    if (v == 109) { return 1; }
    return 0;
}

fn to_ptr_err(v: i32) -> i32 {
    if (v == 109) { return 0; }
    return 1;
}

fn f(v1: i32, v2: i32, v3: i32, v4: i32) -> i32 {
    var e: i32 = 0;
    e += cast_err(v2, v1);
    e += cast_err(v1, v2);
    e += cast_err(v3, v2);
    e += is_ptr(109);
    e += cast_err(v1, 8);
    e += cast_err(v1, 2);
    e += cast_err(2, v1);
    e += to_ptr_err(v1);
    var unused: i32 = v4 + v3;
    if (unused == -999) { e += 100; }
    return e;
}

fn f2(x: i32) -> i32 {
    var unused: i32 = x;
    if (unused == -999) { return 1; }
    return 0;
}

fn f3(y: i32) -> i32 {
    var e: i32 = f2(16);
    if (y != 16) { e += 1; }
    return e;
}

fn f4() -> i32 {
    var e: i32 = 0;
    e += 1;
    e += 1;
    var d: f64 = 3.0;
    var a: f64 = d + 1.0;
    var b: f64 = 1.0 + d;
    var c: f64 = d;
    c -= d;
    e += 1;
    e += 1;
    var unused: f64 = a + b + c;
    if (unused == 999.0) { e += 100; }
    return e;
}

fn f5() -> i32 {
    var e: i32 = 0;
    e += 1;
    e += 1;
    return e;
}

fn f6(a0: i32) -> i32 {
    var e: i32 = 1;
    var counter: i32 = a0 - a0;
    if (counter == -999) { e += 100; }
    return e;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (f(8, 16, 16, 4) != 6) { bad += 1; }
    if (f2(16) != 0) { bad += 1; }
    if (f3(116) != 1) { bad += 1; }
    if (f4() != 4) { bad += 1; }
    if (f5() != 2) { bad += 1; }
    if (f6(10) != 1) { bad += 1; }
    return bad;
}
