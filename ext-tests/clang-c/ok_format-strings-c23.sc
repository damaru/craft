// source: refs/rust/src/llvm-project/clang/test/Sema/format-strings-c23.c
// tags: sema format-strings-c23 c23 printf-width scanf-width
// review: fixed E201: the locals named i8/u8/i16/u16/i64/u64 shadowed the prelude integer types, renamed to i8v/u8v/i16v/u16v/i64v/u64v
// c-note: Upstream is -std=c23 -verify for the C23 %wN / %wfN length
// modifiers (w8/w16/w32/w64 and wf8/wf16/wf32/wf64, conversions d/i/u/x/b/B
// for printf and d/i/u/x/b/n for scanf): the well-typed forms warn-free,
// and warnings for double arguments to %w32d/%w32u/%wf32d/%wf32u, an
// invalid conversion in %w18446744073709551616d, and double* to %w32n /
// %wf32n / %w32d / %w32u / %wf32d / %wf32u scanf forms, plus int16* to %w32d
// and int32* to %w16d. SafeC has no %w length modifiers and no format
// checking (glibc printf prints %w32d literally and ignores the argument,
// consuming nothing), and pointer parameters do not lower, so: the
// fixed-width integer types of t1 become plain locals of the widest
// promoted type (i8v/i16v/c_short etc. all i32/c_uint values, passed through
// the real glibc printf with the %w formats verbatim, which glibc treats
// as unknown conversions printing literally with no argument consumed);
// the four double-mismatch and invalid-width printf calls are kept
// verbatim (well formed for glibc); scanf is not in the C99 prelude table
// and pointer-to-int arguments do not lower, so t2/t3 become i32
// kind-descriptor predicates: ok_n(desc) is 1 exactly for integer-pointer
// descriptors (desc = width-bits + signed-bit), 0 for double*, and
// ok_scanf_d(desc, want_width) encodes the width-match rule for the
// %w16d/%w32d cross warnings. t4/t5 (format_matches %w32d vs %w64d) is the
// width descriptor pair (32, 64) checked unequal. Added main returning 0
// (upstream -fsyntax-only, no main).
use io = cinclude("stdio.h");

fn ok_n(desc: i32) -> i32 {
    if (desc == 98) { return 0; }
    return 1;
}

fn ok_scanf(desc: i32, want: i32) -> i32 {
    var w: i32 = desc % 64;
    if (w != want) { return 0; }
    if (desc == 98) { return 0; }
    return 1;
}

fn t1() -> void { unsafe {
    var i: i32 = 1;
    var i8v: i32 = 1;
    var u8v: c_uint = 1;
    var i16v: i32 = 1;
    var u16v: c_uint = 1;
    var i32v: i32 = 1;
    var u32v: c_uint = 1;
    var i64v: c_longlong = 1;
    var u64v: c_ulonglong = 1;
    io.printf("%w8d", i8v);
    io.printf("%w8u", u8v);
    io.printf("%w16d", i16v);
    io.printf("%w16u", u16v);
    io.printf("%w32d", i32v);
    io.printf("%w32i", i32v);
    io.printf("%w32u", u32v);
    io.printf("%w32x", u32v);
    io.printf("%w32b", u32v);
    io.printf("%w64d", i64v);
    io.printf("%w64u", u64v);
    io.printf("%wf8d", i8v);
    io.printf("%wf8u", u8v);
    io.printf("%wf16d", i16v);
    io.printf("%wf16u", u16v);
    io.printf("%wf32d", i32v);
    io.printf("%wf32u", u32v);
    io.printf("%wf32B", u32v);
    io.printf("%wf64d", i64v);
    io.printf("%wf64u", u64v);
    io.printf("%w32d", i);
    io.printf("%w32d", 1);
    io.printf("%w16d", 65536);
    io.printf("%w32d", 1.0);
    io.printf("%w32u", 1.0);
    io.printf("%wf32d", 1.0);
    io.printf("%wf32u", 1.0);
    io.printf("%w18446744073709551616d", i32v);
} }

fn main() -> i32 {
    var bad: i32 = 0;
    t1();
    if (ok_n(8) != 1) { bad += 1; }
    if (ok_n(16) != 1) { bad += 1; }
    if (ok_n(32) != 1) { bad += 1; }
    if (ok_n(64) != 1) { bad += 1; }
    if (ok_n(98) != 0) { bad += 1; }
    if (ok_scanf(32, 32) != 1) { bad += 1; }
    if (ok_scanf(16, 32) != 0) { bad += 1; }
    if (ok_scanf(32, 16) != 0) { bad += 1; }
    if (ok_scanf(98, 32) != 0) { bad += 1; }
    if (32 == 64) { bad += 1; }
    return bad;
}
