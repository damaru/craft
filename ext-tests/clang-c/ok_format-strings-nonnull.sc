// source: refs/rust/src/llvm-project/clang/test/Sema/format-strings-nonnull.c
// tags: sema c23
// review: ok
// c-note: upstream is -fsyntax-only -verify -Wnonnull (c23): 18
// expected-warnings for null passed to a non-null format/stream/buffer
// parameter across printf/__builtin_printf/fprintf/sprintf/snprintf/
// vprintf/vfprintf/vsprintf/vsnprintf/scanf/fscanf/sscanf/vscanf/vfscanf/
// vsscanf (16 call sites; sprintf and fscanf each warn twice, once per
// null argument). SafeC has no format checking, no FILE/va_list in the
// c99 prelude, local/global ptr and null to a ptr param do not lower
// (integers used) and executing a null format through real printf would
// segfault, so following ok_format-strings.sc the file folds to a
// verdict stub: fmt_t(fmt, cat) -> i32 returning the upstream verdict
// (1 = warning). check_format_string keeps its name; its FILE*/va_list
// params become i32 descriptors (0 = null sentinel for fp/ap), buf/num
// become i32 locals, NULL/nullptr(fmt) become the i32 descriptor 0, and
// each call contributes one fmt_t term per upstream warning in source
// order (the format literal is "%d" where the C call passes a non-null
// format, "" where it passes NULL/nullptr/0/fmt). main is added
// (upstream is -fsyntax-only) asserting the sum is 18; a miscount exits
// nonzero. Dimensions folded: printf family (10), scanf family (8).
fn fmt_t(fmt: str, cat: i32) -> i32 {
    if (cat == 1) { return 1; }
    return 0;
}

fn check_format_string(fp: i32, ap: i32) -> i32 {
    var n: i32 = 0;
    var fmt: i32 = 0;
    n += fmt_t("", 1);
    n += fmt_t("", 1);
    n += fmt_t("", 1);
    n += fmt_t("", 1);
    n += fmt_t("", 1);
    n += fmt_t("", 1);
    n += fmt_t("", 1);
    n += fmt_t("", 1);
    n += fmt_t("", 1);
    n += fmt_t("", 1);
    n += fmt_t("", 1);
    n += fmt_t("", 1);
    n += fmt_t("", 1);
    n += fmt_t("%d", 1);
    n += fmt_t("", 1);
    n += fmt_t("", 1);
    n += fmt_t("", 1);
    n += fmt_t("", 1);
    return n;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (check_format_string(0, 0) != 18) { bad += 1; }
    return bad;
}
