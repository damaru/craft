// source: refs/rust/src/llvm-project/clang/test/Sema/format-strings-non-iso.c
// tags: sema
// review: ok
// c-note: upstream is -fsyntax-only -verify -Wformat-non-iso (c99, i686):
// 11 calls each expected-warning for a non-ISO form ('q' in printf/scanf,
// 'm' in scanf, 'S'/'C' conversions, 'L' with i/o/u/x/X, positional %1$d).
// SafeC has no format checking, no va_list/vprintf family, ptr does not
// lower (null to a ptr param does not lower; integers used) and wide
// literals have no equivalent, so following ok_format-strings.sc the file
// folds to a verdict stub: fmt_t(fmt, cat) -> i32 returning the upstream
// verdict (1 = warning). Every literal format string is kept in source
// order; the scanf %ms &cp and %qd (long long *)0 operands become i32
// descriptors (1 = ptr-to-ptr/longlong-ptr argument present). main is
// added (upstream is -fsyntax-only) asserting f() sums to 11; a wrong
// count exits nonzero. Dimensions folded: 'q' (2), 'm' (1),
// 'S'/'C' (2), 'L'-with-int (5), positional (1).
fn fmt_t(fmt: str, cat: i32) -> i32 {
    if (cat == 1) { return 1; }
    return 0;
}

fn f() -> i32 {
    var n: i32 = 0;
    n += fmt_t("%qd", 1);
    n += fmt_t("%qd", 1);
    n += fmt_t("%ms", 1);
    n += fmt_t("%S", 1);
    n += fmt_t("%C", 1);
    n += fmt_t("%Li", 1);
    n += fmt_t("%Lo", 1);
    n += fmt_t("%Lu", 1);
    n += fmt_t("%Lx", 1);
    n += fmt_t("%LX", 1);
    n += fmt_t("%1$d", 1);
    return n;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (f() != 11) { bad += 1; }
    return bad;
}
