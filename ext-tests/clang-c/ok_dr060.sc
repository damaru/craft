// source: refs/rust/src/llvm-project/clang/test/C/drs/dr060.c
// tags: dr c89 c99 c11 c17 c2x
// review: fixed E401 migration: 10 reads of var array globals `strv`/`wstr` wrapped in the statement form `unsafe { ... }` (ISS-186: a `const` array global is not lowerable); refreshed the stale const-array E601 claim in the c-note
// c-note: upstream FileCheck: `const char str[5]="foo"` and wide
// `const __typeof__(*L"a") wstr[5]=L"foo"` become [5 x i8] c"foo\0\0" and
// [5 x i16/i32] {102,111,111,0,0}. SafeC: item-level str globals fail to
// lower and a const array initialiser is not lowerable either (ISS-186), so
// both stay `var` globals of byte arrays with the padding explicit:
// {102,111,111,0,0} (x as c_char prefix-free integer literals lower per
// array-init precedent; no casts needed), wstr as [5]i32 with the same
// code points (wide char is i16/i32 upstream; i32 keeps values exact,
// L"" wide literal has no SafeC spelling). main added (C has none).
var strv: [5]c_char = [102, 111, 111, 0, 0];
var wstr: [5]i32 = [102, 111, 111, 0, 0];

fn main() -> i32 {
    var bad: i32 = 0;
    unsafe { if ((strv[0] as i32) != 102) { bad += 1; } }
    unsafe { if ((strv[1] as i32) != 111) { bad += 1; } }
    unsafe { if ((strv[2] as i32) != 111) { bad += 1; } }
    unsafe { if ((strv[3] as i32) != 0) { bad += 1; } }
    unsafe { if ((strv[4] as i32) != 0) { bad += 1; } }
    unsafe { if (wstr[0] != 102) { bad += 1; } }
    unsafe { if (wstr[1] != 111) { bad += 1; } }
    unsafe { if (wstr[2] != 111) { bad += 1; } }
    unsafe { if (wstr[3] != 0) { bad += 1; } }
    unsafe { if (wstr[4] != 0) { bad += 1; } }
    return bad;
}
