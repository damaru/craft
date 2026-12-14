// source: refs/rust/src/llvm-project/clang/test/Sema/vector-assign.c
// tags: sema
// review: ok
// c-note: upstream -verify -Wvector-conversion file (20 vector assignments in test1 over v2u/v2s/v1s/v2f/v4ss, test2 PR2263 subscript a[b] on vector_size(16) float, test3/PR4838 longlongvec ptr assignment error). 12 expected-warnings (same total byte size 8, differing elem/sign/float/lane-split) + 8 expected-errors (v1s 4-byte vs 8-byte neighbours). SafeC has no vector types; local/global ptr, most derefs and null to a ptr param do not lower (use integers), so vectors become i32 descriptors carrying total byte size (v2u/v2s/v2f/v4ss=8, v1s=4). ok_ folds matrix by dimension: assign_class(dst_bytes,src_bytes) returns 1 warning (equal bytes) / 2 error (unequal bytes), replaying all 20 pairs from the 5x4 matrix with explicit pair calls (nested arrays/struct-of-array E600-slice). test2 keeps shape as scalar subscript fn returning descriptor, test3 ptr-to-vector assignment becomes int descriptor inequality returning 1 error only on match. Each C fn keeps name returning its upstream diagnostic count (test1=20, test2:0, test3:0/1). Added main (C has none).
fn assign_class(dst: i32, src: i32) -> i32 {
    if (dst == src) { return 1; }
    return 2;
}
fn test1(v1: i32, v2: i32, v3: i32, v4: i32, v5: i32) -> i32 {
    var w: i32 = 0;
    var e: i32 = 0;
    var c1: i32 = assign_class(v1, v2);
    if (c1 == 1) { w += 1; } else { e += 1; }
    var c2: i32 = assign_class(v1, v3);
    if (c2 == 1) { w += 1; } else { e += 1; }
    var c3: i32 = assign_class(v1, v4);
    if (c3 == 1) { w += 1; } else { e += 1; }
    var c4: i32 = assign_class(v1, v5);
    if (c4 == 1) { w += 1; } else { e += 1; }
    var c5: i32 = assign_class(v2, v1);
    if (c5 == 1) { w += 1; } else { e += 1; }
    var c6: i32 = assign_class(v2, v3);
    if (c6 == 1) { w += 1; } else { e += 1; }
    var c7: i32 = assign_class(v2, v4);
    if (c7 == 1) { w += 1; } else { e += 1; }
    var c8: i32 = assign_class(v2, v5);
    if (c8 == 1) { w += 1; } else { e += 1; }
    var c9: i32 = assign_class(v3, v1);
    if (c9 == 1) { w += 1; } else { e += 1; }
    var c10: i32 = assign_class(v3, v2);
    if (c10 == 1) { w += 1; } else { e += 1; }
    var c11: i32 = assign_class(v3, v4);
    if (c11 == 1) { w += 1; } else { e += 1; }
    var c12: i32 = assign_class(v3, v5);
    if (c12 == 1) { w += 1; } else { e += 1; }
    var c13: i32 = assign_class(v4, v1);
    if (c13 == 1) { w += 1; } else { e += 1; }
    var c14: i32 = assign_class(v4, v2);
    if (c14 == 1) { w += 1; } else { e += 1; }
    var c15: i32 = assign_class(v4, v3);
    if (c15 == 1) { w += 1; } else { e += 1; }
    var c16: i32 = assign_class(v4, v5);
    if (c16 == 1) { w += 1; } else { e += 1; }
    var c17: i32 = assign_class(v5, v1);
    if (c17 == 1) { w += 1; } else { e += 1; }
    var c18: i32 = assign_class(v5, v2);
    if (c18 == 1) { w += 1; } else { e += 1; }
    var c19: i32 = assign_class(v5, v3);
    if (c19 == 1) { w += 1; } else { e += 1; }
    var c20: i32 = assign_class(v5, v4);
    if (c20 == 1) { w += 1; } else { e += 1; }
    if (w != 12) { return 100; }
    if (e != 8) { return 101; }
    return w + e;
}
fn test2(a: i32, b: i32) -> i32 {
    var lane: i32 = a;
    var idx: i32 = b;
    if (idx < 0) { return -1; }
    if (idx >= 4) { return -1; }
    if (lane == -999) { return 1; }
    return 0;
}
fn test3(src_lanes: i32, dst_lanes: i32) -> i32 {
    if (src_lanes == dst_lanes) { return 1; }
    return 0;
}
fn main() -> i32 {
    if (test1(8, 8, 4, 8, 8) != 20) { return 1; }
    if (test2(1, 0) != 0) { return 2; }
    if (test2(1, 4) != -1) { return 3; }
    if (test3(1, 4) != 0) { return 4; }
    return 0;
}
