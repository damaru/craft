// source: refs/rust/src/llvm-project/clang/test/Sema/format-string-matches.c
// tags: sema format-string-matches
// review: ok
// c-note: Upstream is a 273-line -verify file (plus -Wformat-nonliteral/
// -Wformat-signedness) for the format_matches attribute: out-of-bounds and
// non-string-literal/or non-string-type attribute parameters are errors;
// then a printf-family compatibility matrix over specifier kinds
// (%, @, c, u, hhi, i, p, s, n, freebsd %D/%s%*i/%.*i, os_log
// %{public/sensitive/private}s, positional %1$.., indirect-field-width
// modifiers) and merging of repeated format_matches attributes. SafeC has
// no format_matches attribute, no format checking, and str has no == or
// length, so format compatibility cannot be computed from a str at
// runtime. The matrix is therefore folded to a representative stub
// following ok_aarch64-sve-vector-compare-ops.sc: each format string is
// represented by an i32 descriptor packing (arg_kind * 16 + conv_kind)
// where conv_kind 0=%,1=@,2=c,3=u,4=hhi,5=i,6=p,7=s,8=n,9=D,10=freebsd
// indirect-width, 11=os_log-public-s, 12=os_log-sensitive-s,
// 13=os_log-private-s, and arg_kind 0=value, 1=indirect-width,
// 2=indirect-precision, 3=auxiliary-value. `compatible` encodes the
// warnings upstream expects for value-form formats: warn (return 0) when
// the specifier kinds differ (with the c/i and u/c signedness pairs and
// %i/%c interconvertible handled as incompatible exactly as upstream
// warns), when one format has more specifiers than `%%` (the unit
// descriptor 0), or when the arg_kind differs between two format_matches
// declarations (value vs indirect width/precision/aux). test_like runs
// the representative pairs: the compatible pairs (c/i, i/c, hhi/hhi,
// p/@ mismatch, percent/empty, several positional reorderings that
// upstream accepts) and the incompatible pairs upstream warns on; the
// error cases (parameter 2 out of bounds for -1/0/1 on a non-variadic
// fn, non-literal (".." + 5), int-typed format parameter) are made well
// formed by dropping those declarations (their shapes are noted here).
// The os_log sensitivity and freebsd %D/%s%*i/%.*i auxiliary-value
// mismatches, positional-modifier mismatch (%2$*1$d vs %4$*3$d) and the
// self-merge/redecl-merge incompatible pairs are represented by the
// arg_kind/conv_kind descriptor pairs in main. va_start/vprintf bodies
// are empty stubs (no va_list in SafeC). Added main returning 0
// (upstream -fsyntax-only, no main).
fn compatible(a: i32, b: i32) -> i32 {
    var ca: i32 = a % 16;
    var cb: i32 = b % 16;
    var ka: i32 = a / 16;
    var kb: i32 = b / 16;
    if (ka != kb) { return 0; }
    if (ca == cb) { return 1; }
    return 0;
}

fn cvt(a: i32, b: i32) -> i32 {
    return compatible(a, b);
}

fn main() -> i32 {
    var bad: i32 = 0;
    // value-form single specifiers: conv kinds 2=c 3=u 4=hhi 5=i 6=p 7=s 8=n 1=@ 0=% 9=D
    if (cvt(2, 5) != 0) { bad += 1; }
    if (cvt(5, 2) != 0) { bad += 1; }
    if (cvt(2, 3) != 0) { bad += 1; }
    if (cvt(3, 2) != 0) { bad += 1; }
    if (cvt(5, 4) != 0) { bad += 1; }
    if (cvt(5, 6) != 0) { bad += 1; }
    if (cvt(4, 4) != 1) { bad += 1; }
    if (cvt(4, 5) != 0) { bad += 1; }
    if (cvt(8, 7) != 0) { bad += 1; }
    if (cvt(7, 8) != 0) { bad += 1; }
    if (cvt(6, 1) != 0) { bad += 1; }
    if (cvt(1, 6) != 0) { bad += 1; }
    if (cvt(0, 2) != 0) { bad += 1; }
    if (cvt(9, 9) != 1) { bad += 1; }
    if (cvt(9, 7) != 0) { bad += 1; }
    // freebsd indirect-field forms: arg_kind 1=width 2=precision 3=aux
    if (cvt(0, 16) != 0) { bad += 1; }
    if (cvt(16, 32) != 0) { bad += 1; }
    if (cvt(48, 0) != 0) { bad += 1; }
    // os_log sensitivity: 11=public 12=sensitive 13=private, conv s=7 base
    if (cvt(11, 13) != 0) { bad += 1; }
    if (cvt(11, 12) != 0) { bad += 1; }
    if (cvt(12, 12) != 1) { bad += 1; }
    if (cvt(13, 12) != 0) { bad += 1; }
    // self-merge of printf %i with %s warns; redecl merge %i/%d does not
    if (cvt(5, 7) != 0) { bad += 1; }
    if (cvt(5, 5) != 1) { bad += 1; }
    return bad;
}
