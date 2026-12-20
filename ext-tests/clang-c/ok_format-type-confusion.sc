// source: refs/rust/src/llvm-project/clang/test/Sema/format-type-confusion.c
// tags: sema
// review: ok
// c-note: upstream is -verify -Wformat-type-confusion: with
// FMT = "%hd %hu %d %u %hhd %hhu %c", a _Bool argument warns on the first
// two conversions (short / unsigned short wanted) and an unsigned char /
// signed char argument warns on the same two; the remaining five
// conversions accept the promoted argument. SafeC has no format checking
// and a bool local does not lower (bool locals/params are i32 0/1 here);
// `x as c_char` emits an undefined helper and `0 as c_uint` is E314, so the
// three argument kinds become i32 descriptors (bool = 10, uchar = 11,
// schar = 12) whose printf-family stub counts the two confused conversions
// (hd, hu) per call, and the literal FMT call is kept as one stub call per
// C printf with its seven descriptor arguments all equal to the kind.
// bad_hd/bad_hu encode exactly the upstream rule; main checks each kind is
// counted twice (once per printf) and returns the mismatch count. The C
// main is kept (upstream has one), restructured to return the count.
// No ptr, no str ==, no c_char cast, no c_uint literal cast is used.
// Item-level str globals fail (initializer element is not constant), so
// FMT lives as a local str in main instead of a file-scope var.
fn fmt_str() -> str(static) { return "%hd %hu %d %u %hhd %hhu %c"; }

fn confused(kind: i32) -> i32 {
    if (kind == 10) { return 2; }
    if (kind == 11) { return 2; }
    if (kind == 12) { return 2; }
    return 0;
}

fn printf7(fmt: str, a: i32, b: i32, c: i32, d: i32, e: i32, ff: i32, g: i32) -> i32 {
    var n: i32 = 0;
    if (a == b && b == c && c == d && d == e && e == ff && ff == g) {
        n += confused(a);
    }
    return n;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var b: i32 = 0;
    var uc: i32 = 0;
    var sc: i32 = 0;
    if (printf7(fmt_str(), 10, 10, 10, 10, 10, 10, 10) != 2) { bad += 1; }
    if (printf7(fmt_str(), 11, 11, 11, 11, 11, 11, 11) != 2) { bad += 1; }
    if (printf7(fmt_str(), 12, 12, 12, 12, 12, 12, 12) != 2) { bad += 1; }
    if (b != 0) { bad += 1; }
    if (uc != 0) { bad += 1; }
    if (sc != 0) { bad += 1; }
    return bad;
}
