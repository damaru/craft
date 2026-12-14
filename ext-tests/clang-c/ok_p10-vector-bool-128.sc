// source: refs/rust/src/llvm-project/clang/test/Parser/p10-vector-bool-128.c
// tags: parser
// review: fixed ISS-173 var global struct-lane reads/write in main wrapped in statement-form unsafe
// c-note: upstream (expected-no-diagnostics) only parses four spellings of
// `vector bool __int128` globals: __vector bool, __vector __bool, vector bool
// and vector __bool. SafeC has no vector types and no __int128, so each
// global becomes an i32 lane-pack struct (two i64-width lanes would need a
// type SafeC lacks; four i32 lanes stand for the 128-bit vector) plus a
// helper that stores the spelling index (0..3) in lane0, so the four
// declarations are distinct values main can check. main is added (C has none).
struct V128 { l0: i32, l1: i32, l2: i32, l3: i32 }
fn mk(spell: i32) -> V128 {
    return V128 { l0: spell, l1: 0, l2: 0, l3: 0 };
}
var v1_bi128: V128 = V128 { l0: 0, l1: 0, l2: 0, l3: 0 };
var v2_bi128: V128 = V128 { l0: 1, l1: 0, l2: 0, l3: 0 };
var v3_bi128: V128 = V128 { l0: 2, l1: 0, l2: 0, l3: 0 };
var v4_bi128: V128 = V128 { l0: 3, l1: 0, l2: 0, l3: 0 };
fn main() -> i32 {
    var bad: i32 = 0;
    if (mk(0).l0 != 0) { bad += 1; }
    unsafe {
        if (v1_bi128.l0 != 0) { bad += 1; }
        if (v2_bi128.l0 != 1) { bad += 1; }
        if (v3_bi128.l0 != 2) { bad += 1; }
        if (v4_bi128.l0 != 3) { bad += 1; }
        if (v1_bi128.l1 + v2_bi128.l2 + v3_bi128.l3 + v4_bi128.l1 != 0) { bad += 1; }
        v4_bi128.l1 = 4;
        if (v4_bi128.l1 != 4) { bad += 1; }
    }
    return bad;
}
