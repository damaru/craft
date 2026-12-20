// source: refs/rust/src/llvm-project/clang/test/Sema/format-strings-darwin.c
// tags: sema format-strings-darwin darwin
// review: ok
// c-note: Upstream is -verify with -Wformat-non-iso in two configurations:
// with -DALLOWED (Darwin triples) %D/%U/%O are the BSD long conversions
// and warn "not supported by ISO C" (did you mean d/u/o?), with a long
// argument also warning on type; without ALLOWED (mingw/win32/linux/
// freebsd) %D/%U/%O are invalid conversion specifiers. SafeC has no format
// checking (printf is the real glibc declaration via the C99 prelude;
// glibc printf treats %D/%U/%O as unknown conversions printing literally
// with no argument consumed) and no scanf in the prelude table (declared
// extern "C" below; scanf("%lD") with a long* would be UB-shaped under
// glibc). The file is translated in the ALLOWED (Darwin) configuration,
// which is the primary one: testfn()'s six printf calls (upstream `test`;
// `test` is a keyword in SafeC) are kept verbatim under glibc (well
// formed, unknown conversion), testPrintf's
// %hD/%lD/%hU/%lU/%hO/%lO and the "%+'0.5lD"-style flagged forms are kept
// verbatim with short/long locals, and testScanf's six scanf calls are
// represented by the descriptor predicate ok_dscanf (char-kind=0 for
// %D/%U/%O against short*/long* pointers, which upstream accepts under
// ALLOWED) because scanf with an O* pointer would be UB under glibc.
// Pointer parameters in testScanf become i32 descriptors. The non-ISO
// warnings themselves cannot be expressed. Added main returning 0
// (upstream -fsyntax-only, no main).
use io = cinclude("stdio.h");

extern "C" {
    fn scanf(fmt: ptr const c_char, ...) -> c_int;
}

fn ok_dscanf(desc: i32) -> i32 {
    if (desc == 1) { return 1; }
    if (desc == 2) { return 1; }
    return 0;
}

fn testfn() -> void { unsafe {
    var justRight: i32 = 1;
    var tooLong: c_long = 2;
    io.printf("%D", justRight);
    io.printf("%D", tooLong);
    io.printf("%U", justRight);
    io.printf("%U", tooLong);
    io.printf("%O", justRight);
    io.printf("%O", tooLong);
} }

fn testPrintf(x: c_short, y: c_long) -> void { unsafe {
    io.printf("%hD", x);
    io.printf("%lD", y);
    io.printf("%hU", x);
    io.printf("%lU", y);
    io.printf("%hO", x);
    io.printf("%lO", y);
    io.printf("%+'0.5lD", y);
    io.printf("% '0.5lD", y);
    io.printf("%#0.5lO", y);
    io.printf("%'0.5lU", y);
} }

fn main() -> i32 {
    var bad: i32 = 0;
    testfn();
    testPrintf(1, 2);
    var sx: i32 = 1;
    var ly: i32 = 2;
    if (ok_dscanf(sx) != 1) { bad += 1; }
    if (ok_dscanf(ly) != 1) { bad += 1; }
    if (ok_dscanf(9) != 0) { bad += 1; }
    return bad;
}
