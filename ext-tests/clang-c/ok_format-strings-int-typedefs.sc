// source: refs/rust/src/llvm-project/clang/test/Sema/format-strings-int-typedefs.c
// tags: sema
// review: ok
// c-note: upstream is a -verify matrix on printf/scanf with
// %j/%z/%t/%l length modifiers against double and int arguments
// (8 printf warnings), the same via scanf with 0/NULL args (8
// warnings), then the four typedefs size_t/intmax_t/uintmax_t/
// ptrdiff_t redefined to void* and retested (4 more warnings: clang
// checks the underlying type). SafeC has no format checking, no
// typedef-to-void* pointer lowering and ptr does not lower, so
// following ok_format-strings.sc the file is folded to stubs:
// fmt_t(fmt, cat) -> i32 returns the upstream verdict (1 = warning,
// 0 = clean) and each function keeps its name and every literal
// format in source order. All 20 calls warn, so every verdict is 1.
// Block-scoped typedef redefinitions are dropped (block-scoped type
// is E399; the crazy-typedef casts become plain 42 constants and the
// underlying-type point is kept only as this note). main is added
// (upstream is -fsyntax-only) asserting test() sums to 20.
// Dimensions folded: printf x8 (%jd %ju %zu %td %lc %ls %S %C),
// scanf x8, crazy-typedef printf x4 (%jd %ju %zu %td).
// test is reserved, so the C function test becomes fn testx.
fn fmt_t(fmt: str, cat: i32) -> i32 {
    if (cat == 1) { return 1; }
    return 0;
}

fn testx() -> i32 {
    var n: i32 = 0;
    n += fmt_t("%jd", 1);
    n += fmt_t("%ju", 1);
    n += fmt_t("%zu", 1);
    n += fmt_t("%td", 1);
    n += fmt_t("%lc", 1);
    n += fmt_t("%ls", 1);
    n += fmt_t("%S", 1);
    n += fmt_t("%C", 1);
    n += fmt_t("%jd", 1);
    n += fmt_t("%ju", 1);
    n += fmt_t("%zu", 1);
    n += fmt_t("%td", 1);
    n += fmt_t("%lc", 1);
    n += fmt_t("%ls", 1);
    n += fmt_t("%S", 1);
    n += fmt_t("%C", 1);
    n += fmt_t("%jd", 1);
    n += fmt_t("%ju", 1);
    n += fmt_t("%zu", 1);
    n += fmt_t("%td", 1);
    return n;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (testx() != 20) { bad += 1; }
    return bad;
}
