// source: refs/rust/src/llvm-project/clang/test/Sema/matrix-cast.c
// tags: sema
// review: ok
// c-note: upstream (-fenable-matrix -verify) expects errors for casts
// between matrix types of different sizes, matrix<->scalar/vector/struct*
// casts, and int-matrix -> float-matrix assignment, while same-size casts
// (char->int->short 4x4, float8x8->double8x8, signed<->unsigned 12x12,
// float5x5->int5x5) are legal. SafeC has no matrix_type/vector_size types,
// `f16` is reserved, an empty struct fails (dummy field) and a ptr cast
// does not lower, so each matrix/vector/empty-struct type becomes a struct
// with a single i32 lane field plus a size tag in main's checks: cx4x4/
// ix4x4/sx4x4 share M4, ix5x5/fx5x5 share M5, vec becomes V1, test_struct
// becomes TStr { dummy: i32 }, float2_8x8/double_8x8 share M8, double_10x10/
// unsigned_int_10x10 share M10, signed/unsigned 12x12 share M12. A cast is
// a helper that casts lane0 explicitly (mixed int arithmetic is E300, so
// every `as` is explicit). Only the well-formed same-size casts are kept;
// the expected-error cross-size/scalar/vector/pointer casts are dropped.
// The struct* m3<->s pair becomes the TStr handle s (an i32) and is dropped
// with the pointer casts. main is added; the C test has none.
struct M4 { lane0: i32 }
struct M5 { lane0: i32 }
struct M8 { lane0: i32 }
struct M10 { lane0: i32 }
struct M12 { lane0: i32 }
struct V1 { lane0: i32 }
struct TStr { dummy: i32 }

fn cast_ix4(m: M4) -> M4 { return M4 { lane0: m.lane0 }; }
fn cast_sx4(m: M4) -> M4 { return M4 { lane0: (m.lane0 as c_short) as i32 }; }
fn cast_ix5(m: M5) -> M5 { return M5 { lane0: m.lane0 }; }
fn cast_f_to_ix5(m: M5) -> M5 { return M5 { lane0: (m.lane0 as f32) as i32 }; }
fn cast_d8(m: M8) -> M8 { return M8 { lane0: (m.lane0 as f64) as i32 }; }
fn cast_u12(m: M12) -> M12 { return M12 { lane0: (m.lane0 as c_uint) as i32 }; }
fn cast_s12(m: M12) -> M12 { return M12 { lane0: m.lane0 }; }

fn f1() -> i32 {
    var m1: M4 = M4 { lane0: 65 };
    var m2: M4 = M4 { lane0: 0 };
    var m3: M4 = M4 { lane0: 0 };
    var m4: M5 = M5 { lane0: 0 };
    var m5: M5 = M5 { lane0: 3 };
    var i: i32 = 0;
    var v: V1 = V1 { lane0: 0 };
    var s: i32 = 0;
    m2 = cast_ix4(m1);
    m3 = cast_sx4(m2);
    m4 = cast_ix5(cast_ix5(m4));
    m4 = cast_f_to_ix5(m5);
    return m2.lane0 + m3.lane0 + m4.lane0 + i + v.lane0 + s;
}

fn f2() -> i32 {
    var m1: M8 = M8 { lane0: 2 };
    var m3: M8 = M8 { lane0: 0 };
    var m4: M12 = M12 { lane0: -7 };
    var m5: M12 = M12 { lane0: 0 };
    var f: f32 = 1.5;
    m3 = cast_d8(m1);
    m5 = cast_u12(m4);
    m4 = cast_s12(m5);
    return m3.lane0 + m4.lane0 + (f as i32);
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (f1() != 133) { bad += 1; }
    if (f2() != -4) { bad += 1; }
    return bad;
}
