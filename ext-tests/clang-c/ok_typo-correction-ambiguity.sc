// source: refs/rust/src/llvm-project/clang/test/Sema/typo-correction-ambiguity.c
// tags: sema
// review: fixed E401 migration: 4 read-only globals `g_107`, `g_108`, `g_109`, `v_63` became const
// c-note: upstream -verify test: typo correction must stay silent on
// ambiguous calls where several corrections compete (v_195/v_231 in
// v_3_0, g_910.xxx in PR50797). Those undeclared-identifier errors are
// dropped; an ok_ file must check clean. The well-formed shape is kept:
// globals v_63/g_107/g_108/g_109 and struct a/g_999/g_998 become i32
// fields/locals (global ptr-style candidates represented as integers),
// v_2_0 keeps its two-i32 signature and is called with in-scope locals
// standing in for the corrected loop/counter values, and PR50797 assigns
// g_999.xxx to itself via a local alias of the field value. main is
// added (upstream has none) and sums the walked values.
struct a_struct { xxx: i32 }
const g_107: i32 = 107;
const g_108: i32 = 108;
const g_109: i32 = 109;
const v_63: i32 = 1;
fn v_2_0(v_452: i32, v_454: i32) -> i32 {
    return v_452 + v_454;
}
fn v_3_0() -> i32 {
    var n: i32 = 0;
    for (var v_345: i32 = 0; v_345 < 3; v_345 += 1) {
        var v_195: i32 = v_345;
        var v_231: i32 = v_345 + 1;
        n += v_2_0(v_195, v_231);
    }
    return n;
}
fn PR50797() -> i32 {
    var g_999: a_struct = a_struct { xxx: 7 };
    var g_998: a_struct = a_struct { xxx: 8 };
    g_999.xxx = g_999.xxx;
    return g_999.xxx + g_998.xxx;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (v_3_0() != 9) { bad += 1; }
    if (PR50797() != 15) { bad += 1; }
    if (g_107 + g_108 + g_109 != 324) { bad += 1; }
    if (v_63 != 1) { bad += 1; }
    return bad;
}
