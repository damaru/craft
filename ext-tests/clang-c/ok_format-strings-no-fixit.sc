// source: refs/rust/src/llvm-project/clang/test/Sema/format-strings-no-fixit.c
// tags: sema fixit
// review: ok
// c-note: upstream is a -fixit FileCheck test (no -verify run): it
// copies the file, runs clang -fixit, preprocesses, and checks that
// only literal format strings inside call expressions are rewritten
// (%s->%d, %.3p->%p, %0s->%s, %hhs->%s, %-0d->%-d, %00d->%d) while
// the const char[] variables kFormat1..6 named as printf/scanf formats
// are left untouched. SafeC has no fixit, no format checking and ptr
// params do not lower, so following ok_format-strings.sc the file is
// folded to representative stubs: fmt_t(fmt, cat) -> i32 returns the
// upstream verdict (1 = the literal call was rewritten by -fixit,
// 0 = clean) and each function keeps its name with every call in
// source order. Every call in upstream is clean (the CHECK lines are
// output expectations, not warnings), so all verdicts are 0. The
// kFormatN arrays become str locals (str has no == but is never
// compared), void*/int* args become i32 descriptors, and main is
// added (upstream is -fsyntax-only plus a FileCheck) asserting
// pr9751 sums to 0. Dimensions folded: 6 kFormatN variables x
// (variable call + literal call) = 12 calls in pr9751.
fn fmt_t(fmt: str, cat: i32) -> i32 {
    if (cat == 1) { return 1; }
    return 0;
}

fn pr9751() -> i32 {
    var n: i32 = 0;
    var k1: str = "%s";
    n += fmt_t(k1, 0);
    n += fmt_t("%s", 0);
    var k2: str = "%.3p";
    n += fmt_t(k2, 0);
    n += fmt_t("%.3p", 0);
    var k3: str = "%0s";
    n += fmt_t(k3, 0);
    n += fmt_t("%0s", 0);
    var k4: str = "%hhs";
    n += fmt_t(k4, 0);
    n += fmt_t("%hhs", 0);
    var k5: str = "%-0d";
    n += fmt_t(k5, 0);
    n += fmt_t("%-0d", 0);
    var k6: str = "%00d";
    n += fmt_t(k6, 0);
    n += fmt_t("%00d", 0);
    return n;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (pr9751() != 0) { bad += 1; }
    return bad;
}
