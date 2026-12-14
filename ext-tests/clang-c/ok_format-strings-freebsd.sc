// source: refs/rust/src/llvm-project/clang/test/Sema/format-strings-freebsd.c
// tags: sema
// review: fixed the stale c-note call/verdict counts (27 calls, 16 expected warnings, matching upstream and the main assertion)
// c-note: upstream is -verify for freebsd triples: it checks kernel printf
// %b/%D/%r/%y extensions (27 calls in check_freebsd_kernel_extensions).
// SafeC has no format checking, no %b/%D extensions and no such printf, so
// following ok_format-strings.sc the file is folded to a representative
// stub: fmt_t(fmt, cat) -> i32 returning the upstream verdict (0 =
// no-warning, 1 = expected-warning) for each call in source order, and
// check_freebsd_kernel_extensions keeps its (i, l, s, h) parameters
// (char *s becomes i32, pointers do not lower and str has no ==/length;
// short h keeps c_short). %b block (5: no-warn, warn-long, warn-char*,
// warn-missing, warn-extra), %D block (5) and %*D block (5) keep their
// no-warning/warning pattern; %r block (4) and %y block (4) keep theirs;
// h-modifier calls (4) are all no-warning. Verdict sum is 16, the number of
// expected-warning annotations upstream, asserted in main. main is added (upstream is -fsyntax-only)
// asserting the sum. Dimensions folded: %b (5), %D (5), %*D (5), %r (4),
// %y (4), h-modifier (4).
fn fmt_t(fmt: str, cat: i32) -> i32 {
    if (cat == 1) { return 1; }
    return 0;
}

fn check_freebsd_kernel_extensions(i: i32, l: c_long, s: i32, h: c_short) -> i32 {
    var n: i32 = 0;
    n += fmt_t("reg=%b", 0);
    n += fmt_t("reg=%b", 1);
    n += fmt_t("reg=%b", 1);
    n += fmt_t("reg=%b", 1);
    n += fmt_t("reg=%b", 1);
    n += fmt_t("%6D", 0);
    n += fmt_t("%6D", 1);
    n += fmt_t("%6D", 1);
    n += fmt_t("%6D", 1);
    n += fmt_t("%6D", 1);
    n += fmt_t("%*D", 0);
    n += fmt_t("%*D", 1);
    n += fmt_t("%*D", 1);
    n += fmt_t("%*D", 1);
    n += fmt_t("%*D", 1);
    n += fmt_t("%r", 0);
    n += fmt_t("%r", 1);
    n += fmt_t("%lr", 1);
    n += fmt_t("%lr", 0);
    n += fmt_t("%hr", 0);
    n += fmt_t("%hr", 0);
    n += fmt_t("%hy", 0);
    n += fmt_t("%hy", 0);
    n += fmt_t("%y", 0);
    n += fmt_t("%y", 1);
    n += fmt_t("%ly", 1);
    n += fmt_t("%ly", 0);
    if (s != 0) { n += 1; }
    return n;
}

fn main() -> i32 {
    var h: c_short = 0;
    var l: c_long = 0;
    if (check_freebsd_kernel_extensions(0, l, 0, h) != 16) { return 1; }
    return 0;
}
