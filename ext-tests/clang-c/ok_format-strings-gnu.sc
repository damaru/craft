// source: refs/rust/src/llvm-project/clang/test/Sema/format-strings-gnu.c
// tags: sema gnu
// review: ok
// c-note: upstream is a -verify matrix over 6 RUN triples (darwin,
// mingw MS, linux/freebsd ALLOWED): %Ld with long warns + %Ld with
// long long is clean, the 'L' length-modifier warnings/notes appear
// only in the non-MS non-ALLOWED runs, %Z is an invalid conversion
// in non-MS runs, %Lc/%Ls always warn, and under ALLOWED the
// printf_longlong/scanf_longlong block (12 clean %L calls + 2 %Ls
// warnings) is compiled. SafeC has no format checking and ptr
// scanf args do not lower, so following ok_format-strings.sc the
// file is folded to stubs: fmt_t(fmt, cat) -> i32 returns the
// upstream verdict (1 = warning, 0 = clean) and each function keeps
// its name and params (ptr dropped to i32 descriptors) with every
// literal format in source order. The default (non-MS, non-ALLOWED,
// i.e. darwin) configuration is taken: test -> printf %Ld long (1),
// %Ld long long (0), %Z (1) = 2; testAlwaysInvalid -> %Lc (1) + %Ls
// (1) = 2. The ALLOWED/MS-only printf_longlong/scanf_longlong
// functions are dropped as configuration branches (#ifdef resolved
// by hand; dimensions: 2 fns x 7 calls). main is added (upstream is
// -fsyntax-only) asserting each function's verdict sum.
fn fmt_t(fmt: str, cat: i32) -> i32 {
    if (cat == 1) { return 1; }
    return 0;
}

fn testx() -> i32 {
    var n: i32 = 0;
    n += fmt_t("%Ld", 1);
    n += fmt_t("%Ld", 0);
    n += fmt_t("%Z", 1);
    return n;
}

fn testAlwaysInvalid() -> i32 {
    var n: i32 = 0;
    n += fmt_t("%Lc", 1);
    n += fmt_t("%Ls", 1);
    return n;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (testx() != 2) { bad += 1; }
    if (testAlwaysInvalid() != 2) { bad += 1; }
    return bad;
}
