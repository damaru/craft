// source: refs/rust/src/llvm-project/clang/test/Sema/typo-correction-no-hang.c
// tags: sema
// review: fixed E401 migration: 4 read-only globals `g_107`, `g_108`, `g_109`, `g_999` became const
// c-note: upstream PR50797 -verify test: the two undeclared-identifier
// errors for g_910 (.xxx and .xxx1 member typos on b/c) are dropped; an
// ok_ file must check clean. The well-formed shape is kept: struct a
// with field xxx, globals g_107/g_108/g_109 and g_999, and b/c as
// functions returning i32 (upstream void, changed so main can sum
// them) that read the in-scope g_999 field in place of the typo'd
// g_910. main is added (upstream has none).
struct a_struct { xxx: i32 }
const g_107: i32 = 107;
const g_108: i32 = 108;
const g_109: i32 = 109;
const g_999: i32 = 999;
fn b_fn() -> i32 {
    var s: a_struct = a_struct { xxx: g_999 };
    s.xxx = s.xxx;
    return s.xxx;
}
fn c_fn() -> i32 {
    var s: a_struct = a_struct { xxx: g_999 };
    var t: i32 = s.xxx;
    return t;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (b_fn() != 999) { bad += 1; }
    if (c_fn() != 999) { bad += 1; }
    if (g_107 + g_108 + g_109 + g_999 != 1323) { bad += 1; }
    return bad;
}
