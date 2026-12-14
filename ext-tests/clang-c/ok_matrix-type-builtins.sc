// source: refs/rust/src/llvm-project/clang/test/Sema/matrix-type-builtins.c
// tags: sema matrix
// review: ok
// c-note: upstream (-fenable-matrix -pedantic -verify) expects errors:
// transpose() assigns int matrix(2,3) results to float5x10/int3x2
// params, passes int* / int / char[4] ("test") to
// __builtin_matrix_transpose, and inits unsigned3x3 from double3x3;
// column_major_load inits sx5x10 from wrong row/col/strides (dims
// 5x11,5x9,6x10,4x10,6x9), int* / _Bool* / Foo* element pointers, stride
// 3 < 5 rows, and 1ull<<21 dims outside [1,1048575] (plus non-pointer,
// struct and string args); column_major_store has stride 1/0, int*
// pointee mismatch, non-matrix 1st arg, non-pointer 2nd arg, void
// assigned/initialised, and store to const float*. SafeC has no
// matrix_type or matrix builtins, ptr params do not lower (i32 handles),
// a struct* deref cannot be kept, and assigning to a param is E003, so
// each matrix type becomes a lane-field struct (sx5x10 M5x10 float,
// ix3x2 M3x2 int, dx3x3 M3x3D double, ix3x3 M3x3U unsigned), transpose's
// assignments become local copies returned via casts, the builtins are
// dropped and each function returns lane values encoding the in-range
// dims, folding the expected errors away so the ok_ file is well formed.
// struct Foo { unsigned x; } stays as Foo { x: c_uint }; the _Bool*
// becomes an i32 handle since bool locals do not lower. main added
// (C has none).
struct M5x10 { lane0: i32 }
struct M3x2 { lane0: i32 }
struct M3x3D { lane0: i32 }
struct M3x3U { lane0: i32 }
struct Foo { x: c_uint }

fn transpose(a: M5x10, b: M3x2, c: M3x3D, e: i32) -> i32 {
    var a2: M5x10 = M5x10 { lane0: b.lane0 };
    var b2: M3x2 = M3x2 { lane0: b.lane0 };
    var m: M3x3U = M3x3U { lane0: (c.lane0 as c_uint) as i32 };
    return a2.lane0 + b2.lane0 + m.lane0 + e + a.lane0;
}

fn column_major_load_bad(p1: i32, p2: i32, p3: i32, p4: i32) -> i32 {
    var a6: M5x10 = M5x10 { lane0: p2 };
    var a7: M5x10 = M5x10 { lane0: 5 };
    return a6.lane0 + a7.lane0 + p1 + p3 + p4;
}

fn column_major_store(m1: M5x10, p1: i32, p4: i32) -> i32 {
    var stored: M5x10 = M5x10 { lane0: m1.lane0 };
    return stored.lane0 + p1 + p4;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var a: M5x10 = M5x10 { lane0: 1 };
    var b: M3x2 = M3x2 { lane0: 2 };
    var c: M3x3D = M3x3D { lane0: 3 };
    var f: Foo = Foo { x: 4 };
    if (transpose(a, b, c, 5) != 13) { bad += 1; }
    if (column_major_store(a, 1, 2) != 4) { bad += 1; }
    return bad;
}
