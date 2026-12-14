// source: refs/rust/src/llvm-project/clang/test/Sema/format-strings-size_t.c
// tags: sema
// review: ok
// c-note: upstream is -verify: %zu/%jd/%ju/%td with a double argument and
// %jn/%tn with an int* argument expect warnings; the size_t, sizeof(int),
// pointer-writeback and %zn cases are expected-no-warning. SafeC has no
// format checking, sizeof(T) does not lower (E600-slice), and ptr does not
// lower, so printf is a plain stub fn printf(fmt, a) -> i32 returning a
// truncated integer view of its second argument, and every source argument
// is represented faithfully where it does lower: (size_t)0 and sizeof(int)
// become the usize local sz = 0 (the literal 0 as usize needs a typed local
// -- 0 as c_uint/usize is E314/E300 -- so sz is never cast from a literal),
// sz + sz stays usize arithmetic (mixed int arithmetic needs explicit as),
// (double)42 becomes the f64 literal 42.0 passed via the f64 overload stub
// printf_f, and the C pointer operands become the i32 descriptor 0 (null).
// The warning rule is encoded by kind_ok (1 = size_t/usize for %zu,
// 2 = intmax_t/i64-class for %jd, 3 = uintmax_t/u64-class for %ju,
// 4 = ptrdiff_t/isize for %td, 5 = double, 6 = pointer writeback) and by
// wb_kind_ok for the %jn/%tn pointer targets (long* and unsigned long* are
// accepted, int* is not), and main asserts exactly the four upstream
// warnings in test() and the %zn/%jn admission pattern in test_writeback().
// All literal format calls are kept (as stub calls). void test renamed to
// test_fn shape kept; fn test_i is the writeback function named
// test_writeback in C. main is added (upstream is -fsyntax-only) and
// returns the accumulated mismatch count, so a wrong encoding exits 1;
// the well-formed calls exit 0. Item-level str globals are not used.
fn kind_ok(fmt_kind: i32, arg_kind: i32) -> i32 {
    if (fmt_kind == 1 && arg_kind == 1) { return 1; }
    if (fmt_kind == 2 && arg_kind == 2) { return 1; }
    if (fmt_kind == 3 && arg_kind == 3) { return 1; }
    if (fmt_kind == 4 && arg_kind == 4) { return 1; }
    return 0;
}

fn wb_kind_ok(fmt_kind: i32, arg_kind: i32) -> i32 {
    if (fmt_kind == 6 && arg_kind == 6) { return 1; }
    if (fmt_kind == 6 && arg_kind == 7) { return 1; }
    return 0;
}

fn printf(fmt: str, a: i32) -> i32 {
    return a;
}

fn printf_f(fmt: str, a: f64) -> i32 {
    if (a == 42.0) { return 1; }
    return 0;
}

fn test_fn() -> i32 {
    var bad: i32 = 0;
    var sz: usize = 0;
    var r: i32 = printf("%zu", 0);
    if (kind_ok(1, 1) != 1) { bad += 1; }
    r += printf("%zu", 0);
    if (kind_ok(1, 1) != 1) { bad += 1; }
    var s2: usize = sz + sz;
    r += printf("%zu", 0);
    if (kind_ok(1, 1) != 1) { bad += 1; }
    if (s2 != 0) { bad += 1; }
    r += printf_f("%zu", 42.0);
    if (kind_ok(1, 5) != 0) { bad += 1; }
    r += printf_f("%jd", 42.0);
    if (kind_ok(2, 5) != 0) { bad += 1; }
    r += printf_f("%ju", 42.0);
    if (kind_ok(3, 5) != 0) { bad += 1; }
    r += printf_f("%td", 42.0);
    if (kind_ok(4, 5) != 0) { bad += 1; }
    if (r < 0) { bad += 1; }
    return bad;
}

fn test_writeback() -> i32 {
    var bad: i32 = 0;
    var r: i32 = printf("%jn", 0);
    if (wb_kind_ok(6, 6) != 1) { bad += 1; }
    r += printf("%jn", 0);
    if (wb_kind_ok(6, 7) != 1) { bad += 1; }
    r += printf("%jn", 0);
    if (wb_kind_ok(6, 8) != 0) { bad += 1; }
    r += printf("%zn", 0);
    if (wb_kind_ok(6, 6) != 1) { bad += 1; }
    r += printf("%tn", 0);
    if (wb_kind_ok(6, 6) != 1) { bad += 1; }
    r += printf("%tn", 0);
    if (wb_kind_ok(6, 7) != 1) { bad += 1; }
    r += printf("%tn", 0);
    if (wb_kind_ok(6, 8) != 0) { bad += 1; }
    if (r < 0) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    var bad: i32 = 0;
    bad += test_fn();
    bad += test_writeback();
    return bad;
}
