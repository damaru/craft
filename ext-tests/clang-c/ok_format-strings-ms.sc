// source: refs/rust/src/llvm-project/clang/test/Sema/format-strings-ms.c
// tags: sema ms
// review: ok
// c-note: upstream is a -verify matrix in MS-compatibility mode
// (%I32/%I64/%I/%w length modifiers, %Z conversion), plus a split-off
// NON_ISO_WARNING run with 5 'not supported by ISO C' warnings.
// SafeC has no format checking and ptr/scanf-pointer args do not
// lower, so following ok_format-strings.sc the file is folded to
// stubs: fmt_t(fmt, cat) -> i32 returns the upstream verdict
// (1 = warning, 0 = clean) and each function keeps its name and
// params (wchar_t pointer -> i32 descriptor, char* -> str) with
// every literal format in source order. The NON_ISO_WARNING branch
// is dropped (#ifdef resolved by hand; 1 fn x 5 calls). Verdicts:
// signed_test %I64d/%I32d/%Id = 1+1+1, unsigned_test %I64u/%I32u/%Iu
// = 1+1+1, w_test printf x6 clean + printf bad x6 warn + scanf x6
// clean + scanf bad x6 warn = 12, h_test printf x4 warn + scanf x4
// warn = 8, z_test %Z/%hZ/%lZ/%wZ clean + %hhZ warn + scanf %Z warn
// = 2. main is added (upstream is -fsyntax-only) asserting each
// function's verdict sum. Dimensions folded: signed/unsigned x3,
// w x24, h x8, z x6, non_iso x5 (dropped branch).
fn fmt_t(fmt: str, cat: i32) -> i32 {
    if (cat == 1) { return 1; }
    return 0;
}

fn signed_test() -> i32 {
    var n: i32 = 0;
    n += fmt_t("val = %I64d\n", 1);
    n += fmt_t("val = %I32d\n", 1);
    n += fmt_t("val = %Id\n", 1);
    return n;
}

fn unsigned_test() -> i32 {
    var n: i32 = 0;
    n += fmt_t("val = %I64u\n", 1);
    n += fmt_t("val = %I32u\n", 1);
    n += fmt_t("val = %Iu\n", 1);
    return n;
}

fn w_test(c: c_ushort, s: i32) -> i32 {
    var n: i32 = 0;
    n += fmt_t("%wc", 0);
    n += fmt_t("%wC", 0);
    n += fmt_t("%C", 0);
    n += fmt_t("%ws", 0);
    n += fmt_t("%wS", 0);
    n += fmt_t("%S", 0);
    n += fmt_t("%wc", 0);
    n += fmt_t("%wC", 0);
    n += fmt_t("%C", 0);
    n += fmt_t("%ws", 0);
    n += fmt_t("%wS", 0);
    n += fmt_t("%S", 0);
    n += fmt_t("%wc", 1);
    n += fmt_t("%wC", 1);
    n += fmt_t("%C", 1);
    n += fmt_t("%ws", 1);
    n += fmt_t("%wS", 1);
    n += fmt_t("%S", 1);
    n += fmt_t("%wc", 1);
    n += fmt_t("%wC", 1);
    n += fmt_t("%C", 1);
    n += fmt_t("%ws", 1);
    n += fmt_t("%wS", 1);
    n += fmt_t("%S", 1);
    return n;
}

fn h_test(c: i32, s: str) -> i32 {
    var n: i32 = 0;
    n += fmt_t("%hc", 1);
    n += fmt_t("%hC", 1);
    n += fmt_t("%hs", 1);
    n += fmt_t("%hS", 1);
    n += fmt_t("%hc", 1);
    n += fmt_t("%hC", 1);
    n += fmt_t("%hs", 1);
    n += fmt_t("%hS", 1);
    return n;
}

fn z_test(p: i32) -> i32 {
    var n: i32 = 0;
    n += fmt_t("%Z", 0);
    n += fmt_t("%hZ", 0);
    n += fmt_t("%lZ", 0);
    n += fmt_t("%wZ", 0);
    n += fmt_t("%hhZ", 1);
    n += fmt_t("%Z", 1);
    return n;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (signed_test() != 3) { bad += 1; }
    if (unsigned_test() != 3) { bad += 1; }
    if (w_test(0, 0) != 12) { bad += 1; }
    if (h_test(0, "x") != 8) { bad += 1; }
    if (z_test(0) != 2) { bad += 1; }
    return bad;
}
