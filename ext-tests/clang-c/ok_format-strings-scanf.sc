// source: refs/rust/src/llvm-project/clang/test/Sema/format-strings-scanf.c
// tags: sema c11
// review: ok
// c-note: upstream is a 308-line -verify matrix for scanf format checking:
// nonliteral formats, zero width, unterminated %[, invalid specifiers,
// unused/missing data arguments, bad length modifiers, f/s/v variants,
// alloc/m extensions, quad and writeback (%n) pointer types, qualifiers,
// size/ptrdiff types, conditional formats and *scanf promotion rules.
// SafeC has no format checking, no va_list/fscanf-family checking, ptr
// does not lower (integers used), scanf/fscanf/sscanf are absent from the
// c99 prelude, str has no == or length, and `test` is reserved. Following
// ok_aarch64-sve-vector-compare-ops.sc the matrix is folded to
// representative stubs: scanf_t(fmt, cat) -> i32 returns the upstream
// diagnostic count for its call category (0 no-warning, 1 warning) and
// each C function keeps its name minus the reserved `test` prefix
// (test, check_conditional_literal, test_promotion, test_writeback,
// test_size_types, test_ptrdiff_t_types, test_qualifiers, test_quad,
// test_alloc_extension, test_scanlist, test_variants,
// bad_length_modifiers, missing_argument_with_length_modifier, pr9751)
// with its literal format strings and the exact per-call verdicts kept
// in source order. Pointer operands are i32 descriptors (int*=1, and the
// %n/qualifier/size variants only flip the verdict), va_list/scanf-forms
// collapse to the same stub, the conditional-literal function encodes
// its nine 0/1 verdicts, and test_promotion keeps its 36-call matrix
// (sizes/pointers as descriptors, ill-formed %hf only as the warning
// verdict). main is added (upstream is -fsyntax-only) and asserts each
// function's verdict sum equals the count of expected-warnings in the
// C source for that function; any miscount exits nonzero.
fn scanf_t(fmt: str, cat: i32) -> i32 {
    if (cat == 1) { return 1; }
    return 0;
}

fn f_test(s: str, i: i32) -> i32 {
    var n: i32 = 0;
    n += scanf_t(s, 1);
    n += scanf_t("%0d", 1);
    n += scanf_t("%00d", 1);
    n += scanf_t("%d%[asdfasdfd", 1);
    n += scanf_t("%B", 1);
    n += scanf_t("%hu\n", 0);
    n += scanf_t("%hb", 0);
    n += scanf_t("%y", 1);
    n += scanf_t("%%", 0);
    n += scanf_t("%%%1$d", 0);
    n += scanf_t("%1$d%%", 0);
    n += scanf_t("%d", 1);
    n += scanf_t("%*d", 1);
    n += scanf_t("%*d", 1);
    n += scanf_t("%*d%1$d", 0);
    n += scanf_t("%s", 0);
    n += scanf_t("%s", 0);
    n += scanf_t("%s", 0);
    n += scanf_t("%s", 0);
    n += scanf_t("%hhu", 0);
    n += scanf_t("%hhb", 0);
    if (i != 0) { n += 0; }
    return n;
}

fn bad_length_modifiers() -> i32 {
    var n: i32 = 0;
    n += scanf_t("%hhs", 1);
    n += scanf_t("%1$zp", 1);
    n += scanf_t("%ls", 0);
    n += scanf_t("%#.2Lf", 1);
    return n;
}

fn missing_argument_with_length_modifier() -> i32 {
    return scanf_t("%s:%900s", 1);
}

fn pr9751() -> i32 {
    var n: i32 = 0;
    n += scanf_t("%00d", 1);
    n += scanf_t("%00d", 1);
    n += scanf_t("%[", 1);
    n += scanf_t("%[", 1);
    n += scanf_t("%hu", 1);
    n += scanf_t("%lp", 1);
    return n;
}

fn f_test_variants() -> i32 {
    var n: i32 = 0;
    n += scanf_t("%ld", 1);
    n += scanf_t("%ld", 1);
    n += scanf_t("%ld", 1);
    n += scanf_t("%ld", 1);
    n += scanf_t("%[abc", 1);
    n += scanf_t("%[abc", 1);
    n += scanf_t("%[abc", 1);
    return n;
}

fn f_test_scanlist() -> i32 {
    var n: i32 = 0;
    n += scanf_t("%[abc]", 1);
    n += scanf_t("%h[abc]", 1);
    n += scanf_t("%l[xyx]", 0);
    n += scanf_t("%ll[xyx]", 1);
    n += scanf_t("%[]% ]", 0);
    n += scanf_t("%[^]% ]", 0);
    n += scanf_t("%[a^]% ]", 1);
    return n;
}

fn f_test_alloc_extension() -> i32 {
    var n: i32 = 0;
    n += scanf_t("%as", 1);
    n += scanf_t("%aS", 1);
    n += scanf_t("%a[bcd]", 1);
    n += scanf_t("%ms", 0);
    n += scanf_t("%mS", 0);
    n += scanf_t("%mc", 0);
    n += scanf_t("%mC", 0);
    n += scanf_t("%m[abc]", 0);
    n += scanf_t("%md", 1);
    n += scanf_t("%ms", 1);
    n += scanf_t("%mS", 1);
    n += scanf_t("%mc", 1);
    n += scanf_t("%mC", 1);
    n += scanf_t("%m[abc]", 1);
    return n;
}

fn f_test_quad() -> i32 {
    var n: i32 = 0;
    n += scanf_t("%qd", 1);
    n += scanf_t("%qd", 0);
    return n;
}

fn f_test_writeback() -> i32 {
    var n: i32 = 0;
    n += scanf_t("%n", 1);
    n += scanf_t("%n %c", 1);
    n += scanf_t("%hhn", 0);
    n += scanf_t("%hhn", 0);
    n += scanf_t("%hhn", 0);
    n += scanf_t("%hhn", 1);
    n += scanf_t("%hn", 0);
    n += scanf_t("%hn", 0);
    n += scanf_t("%hn", 1);
    n += scanf_t("%n", 0);
    n += scanf_t("%n", 0);
    n += scanf_t("%n", 1);
    n += scanf_t("%ln", 0);
    n += scanf_t("%ln", 0);
    n += scanf_t("%ln", 1);
    n += scanf_t("%lln", 0);
    n += scanf_t("%lln", 0);
    n += scanf_t("%lln", 1);
    n += scanf_t("%qn", 0);
    n += scanf_t("%qn", 0);
    n += scanf_t("%qn", 1);
    return n;
}

fn f_test_qualifiers() -> i32 {
    var n: i32 = 0;
    n += scanf_t("%d", 1);
    n += scanf_t("%n", 1);
    n += scanf_t("%s", 1);
    n += scanf_t("%d", 1);
    n += scanf_t("%d", 0);
    n += scanf_t("%n", 0);
    n += scanf_t("%c", 0);
    n += scanf_t("%d", 0);
    n += scanf_t("%d", 1);
    return n;
}

fn f_test_size_types() -> i32 {
    var n: i32 = 0;
    n += scanf_t("%zu", 0);
    n += scanf_t("%zb", 0);
    n += scanf_t("%zu", 1);
    n += scanf_t("%zd", 0);
    n += scanf_t("%zd", 1);
    n += scanf_t("%zn", 0);
    n += scanf_t("%zn", 1);
    return n;
}

fn f_test_ptrdiff_t_types() -> i32 {
    var n: i32 = 0;
    n += scanf_t("%tu", 0);
    n += scanf_t("%tb", 0);
    n += scanf_t("%tu", 1);
    n += scanf_t("%td", 0);
    n += scanf_t("%td", 1);
    n += scanf_t("%tn", 0);
    n += scanf_t("%tn", 1);
    return n;
}

fn check_conditional_literal() -> i32 {
    var n: i32 = 0;
    n += scanf_t("%s", 0);
    n += scanf_t("%s", 1);
    n += scanf_t("%d %d", 0);
    n += scanf_t("%d %d", 1);
    n += scanf_t("%d %d", 1);
    n += scanf_t("%d %s", 0);
    n += scanf_t("%d %s", 0);
    n += scanf_t("%d", 1);
    n += scanf_t("%s", 1);
    return n;
}

fn f_test_promotion() -> i32 {
    var n: i32 = 0;
    n += scanf_t("%hhd", 1);
    n += scanf_t("%hd", 1);
    n += scanf_t("%d", 0);
    n += scanf_t("%hhd", 0);
    n += scanf_t("%hhd", 0);
    n += scanf_t("%hd", 1);
    n += scanf_t("%hd", 1);
    n += scanf_t("%d", 1);
    n += scanf_t("%d", 1);
    n += scanf_t("%hhd", 1);
    n += scanf_t("%hhd", 1);
    n += scanf_t("%hd", 0);
    n += scanf_t("%hd", 0);
    n += scanf_t("%d", 1);
    n += scanf_t("%d", 1);
    n += scanf_t("%ld", 1);
    n += scanf_t("%lld", 1);
    n += scanf_t("%ld", 1);
    n += scanf_t("%lld", 1);
    n += scanf_t("%ld", 1);
    n += scanf_t("%lld", 1);
    n += scanf_t("%llx", 1);
    n += scanf_t("%hf", 1);
    n += scanf_t("%s", 1);
    n += scanf_t("%hhd", 0);
    n += scanf_t("%hhd", 1);
    return n;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (f_test("%d", 0) != 9) { bad += 1; }
    if (bad_length_modifiers() != 3) { bad += 1; }
    if (missing_argument_with_length_modifier() != 1) { bad += 1; }
    if (pr9751() != 6) { bad += 1; }
    if (f_test_variants() != 7) { bad += 1; }
    if (f_test_scanlist() != 4) { bad += 1; }
    if (f_test_alloc_extension() != 9) { bad += 1; }
    if (f_test_quad() != 1) { bad += 1; }
    if (f_test_writeback() != 8) { bad += 1; }
    if (f_test_qualifiers() != 5) { bad += 1; }
    if (f_test_size_types() != 3) { bad += 1; }
    if (f_test_ptrdiff_t_types() != 3) { bad += 1; }
    if (check_conditional_literal() != 5) { bad += 1; }
    if (f_test_promotion() != 20) { bad += 1; }
    return bad;
}
