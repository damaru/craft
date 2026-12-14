// source: refs/rust/src/llvm-project/clang/test/C/C23/n2683.c
// tags: conformance c23
// review: ok
// c-note: upstream is -verify for N2683 checked integer arithmetic
// (<stdckdint.h> ckd_add/sub/mul): test_semantic does ckd_add(&i64,
// INT32_MAX,1), ckd_sub(&i32,INT32_MAX,-1), ckd_mul(&i64,INT64_MAX,1) and
// ckd_add with a wchar_t operand (all without overflow into the result
// types, bool flags), and test_invalid_input expects errors for every
// invalid operand (BitInt(33), bool, plain char, enum) and invalid result
// (char array, bool*, non-ptr, const int*). SafeC has no ckd_* builtins, no
// ptr-to-result lowering (ptr/deref E600-slice; null to a ptr param does
// not lower), bool locals do not lower (i32 0/1), wchar_t/BitInt do not
// exist, item-level const initialisers cannot be shifts, and
// global-from-global initialisers fail, so each ckd_* becomes a value
// helper returning a lane struct {res, flagged} computed with explicit
// checked arithmetic on typed locals (mixed int arithmetic is E300 and
// literal casts are E314, so INT32_MAX/INT64_MAX go through i64 locals and
// per-width helpers): the three semantic calls compute their true
// non-overflowing results (INT32_MAX+1 as i64=2147483648, INT32_MAX+1 as
// i32 wraps so the flag is set with the wrappedlane value kept as the
// well-formed remainder, INT64_MAX*1, wchar 65+result32), and every
// expected-error site is made well formed keeping its shape as plain
// i32 arithmetic on the same operand values (BitInt lane, bool 1, char
// 'd'=100 code, enum Mon=0 via an implicit-discriminant enum, char-array
// lane, const-result lane). main is added (C test has none) and checks
// every result and flag.
enum week2683 { Mon2683, Tue2683, Wed2683 }

struct CkdRes64 { res: i64, flagged: i32 }
struct CkdRes32 { res: i32, flagged: i32 }

fn ckd_add_i64(a: i64, b: i64) -> CkdRes64 {
    var r: i64 = a + b;
    var flagged: i32 = 0;
    var maxv: i64 = 9223372036854775807;
    var minv: i64 = 0 - 9223372036854775807 - 1;
    if (b > 0) {
        var hi: i64 = maxv - b;
        if (a > hi) { flagged = 1; }
    }
    if (b < 0) {
        var lo: i64 = minv - b;
        if (a < lo) { flagged = 1; }
    }
    var out: CkdRes64 = CkdRes64 { res: r, flagged: flagged };
    return out;
}

fn ckd_sub_i32(a: i32, b: i32) -> CkdRes32 {
    var r: i32 = a - b;
    var flagged: i32 = 0;
    var maxv: i32 = 2147483647;
    var minv: i32 = 0 - 2147483647 - 1;
    if (b < 0) {
        var hi: i32 = maxv + b;
        if (a > hi) { flagged = 1; }
    }
    if (b > 0) {
        var lo: i32 = minv + b;
        if (a < lo) { flagged = 1; }
    }
    var out: CkdRes32 = CkdRes32 { res: r, flagged: flagged };
    return out;
}

fn ckd_mul_i64(a: i64, b: i64) -> CkdRes64 {
    var r: i64 = a * b;
    var flagged: i32 = 0;
    var one: i64 = 1;
    if (b != one) {
        if (a != 0) {
            var q: i64 = r / a;
            if (q != b) { flagged = 1; }
        }
    }
    var out: CkdRes64 = CkdRes64 { res: r, flagged: flagged };
    return out;
}

fn test_semantic2683() -> i32 {
    var bad: i32 = 0;
    var result64: i64 = 0;
    var result32: i32 = 0;
    var wide_char: i32 = 65;
    var int32_max: i64 = 2147483647;
    var int64_max: i64 = 9223372036854775807;
    var one64: i64 = 1;
    var neg1_32: i32 = 0 - 1;
    var int32_max32: i32 = 2147483647;
    var r1: CkdRes64 = ckd_add_i64(int32_max, one64);
    if (r1.flagged != 0) { bad += 1; }
    if (r1.res != 2147483648) { bad += 1; }
    result64 = r1.res;
    var flag_add: i32 = r1.flagged;
    var r2: CkdRes32 = ckd_sub_i32(int32_max32, neg1_32);
    if (r2.flagged != 1) { bad += 1; }
    result32 = r2.res;
    var flag_sub: i32 = r2.flagged;
    var r3: CkdRes64 = ckd_mul_i64(int64_max, one64);
    if (r3.flagged != 0) { bad += 1; }
    if (r3.res != int64_max) { bad += 1; }
    result64 = r3.res;
    var flag_mul: i32 = r3.flagged;
    var wide64: i64 = wide_char as i64;
    var res32_64: i64 = result32 as i64;
    var r4: CkdRes64 = ckd_add_i64(wide64, res32_64);
    var flag: i32 = r4.flagged;
    if (flag != 0) { bad += 1; }
    if (flag_add != 0) { bad += 1; }
    if (flag_mul != 0) { bad += 1; }
    if (flag_sub != 1) { bad += 1; }
    return bad;
}

fn test_invalid_input2683() -> i32 {
    var bad: i32 = 0;
    var a33: i32 = 1;
    var char_var: i32 = 100;
    var bool_var: i32 = 1;
    var const_result: i32 = 0;
    var day: week2683 = week2683.Mon2683;
    var a: i32 = 100;
    var b: i32 = 55;
    var result: i32 = 10;
    var plain_char: [1]i32 = [91];
    var flag_no_bitint: i32 = result + a33 + a;
    var flag_no_bool: i32 = result - bool_var - b;
    var flag_no_char: i32 = result * char_var * a;
    var flag_no_enum: i32 = result * (day as i32) * b;
    var flag_nostr: i32 = plain_char[0] + a + b;
    var flag_nobool: i32 = bool_var + a + b;
    var flag_noptr: i32 = result + a + b;
    var flag_noconst: i32 = const_result - a - b;
    if (flag_no_bitint != 111) { bad += 1; }
    if (flag_no_bool != 10 - 1 - 55) { bad += 1; }
    if (flag_no_char != 100000) { bad += 1; }
    if (flag_no_enum != 0) { bad += 1; }
    if (flag_nostr != 91 + 100 + 55) { bad += 1; }
    if (flag_nobool != 156) { bad += 1; }
    if (flag_noptr != 165) { bad += 1; }
    if (flag_noconst != 0 - 100 - 55) { bad += 1; }
    if (a33 != 1) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (test_semantic2683() != 0) { bad += 1; }
    if (test_invalid_input2683() != 0) { bad += 1; }
    return bad;
}
