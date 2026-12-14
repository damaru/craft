// source: refs/rust/src/llvm-project/clang/test/Sema/static-array.c
// tags: sema
// review: ok
// c-note: upstream is a -verify file for C99 `static` array parameters:
// cat0(int a[static 0]) zero-size-extension warning + null-to-static
// warning, cat(int a[static 3]) too-small-array warnings for a[2] and
// for char d[4]/e[12] (coded as int* bytes 4/12) plus incompatible-
// pointer errors for cat(d)/cat(e), vat(int i, int a[static i]) null
// warning, typedef td[static 3] / fp(int[static 42]) declarator
// errors, g's local static/const/volatile/restrict array declarator
// errors, h's nested [static const 10][42] prototype (no warning),
// i/j non-outermost derivation errors, k/l/m/n/q pointer/array-of-
// function/block-pointer prototype forms, o array-of-functions error,
// p block-pointer error, and r's old-style definition
// `void r(x) int x[restrict]; {}` (no warning). An ok_ file must be
// well formed, so: `static N` in a parameter (no SafeC form, ptr/array
// params do not lower for null/size checks) becomes an explicit i32
// min-size parameter with the array itself replaced by i32 element-
// count descriptors (array-of-struct/ptr params do not lower; null
// passed to a ptr param does not lower, so 0 is the null descriptor);
// cat0/cat/vat keep their names/signatures with (n, elems) descriptors
// and return 1 when elems >= required and non-null else 0, so the
// upstream too-small/null warnings become the checked 0 results and
// the incompatible-pointer cat(d)/cat(e) calls become the descriptor
// calls with those counts; the typedef/local declarator error forms
// (td, g's locals) become plain [N]i32 arrays; fp/h/i/j/k/l/m/n/o/p/q
// prototype-only forms become plain stub fns taking i32 counts
// (block pointers and array-of-functions have no SafeC form, kept as
// the prototype shape with i32 params); r becomes a plain fn taking
// the restrict array as a count descriptor. Local/global ptr and
// most derefs do not lower, so f(int *p) becomes f(p: i32) with array
// args as counts. main is added (C test has none).
fn cat0(a: i32) -> i32 {
    if (a == 0) { return 0; }
    return 1;
}

fn cat(a: i32) -> i32 {
    if (a == 0) { return 0; }
    if (a < 3) { return 0; }
    return 1;
}

fn vat(i: i32, a: i32) -> i32 {
    if (a == 0) { return 0; }
    if (a < i) { return 0; }
    return 1;
}

fn f(p: i32) -> i32 {
    var bad: i32 = 0;
    var a2: i32 = 2;
    var b3: i32 = 3;
    var c4: i32 = 4;
    var d4: i32 = 4;
    var e12: i32 = 12;
    if (cat0(0) != 0) { bad += 1; }
    if (cat(0) != 0) { bad += 1; }
    if (cat(a2) != 0) { bad += 1; }
    if (cat(b3) != 1) { bad += 1; }
    if (cat(c4) != 1) { bad += 1; }
    if (cat(p) != 1) { bad += 1; }
    if (vat(1, 0) != 0) { bad += 1; }
    if (vat(3, b3) != 1) { bad += 1; }
    if (cat(d4 / 4) != 0) { bad += 1; }
    if (cat(e12) != 1) { bad += 1; }
    return bad;
}

type td = [3]i32;

fn fp_stub(x: i32) -> i32 { return x; }
fn h_stub(x: i32) -> i32 { return x; }
fn i_stub(x: i32) -> i32 { return x; }
fn j_stub(x: i32) -> i32 { return x; }
fn k_stub(x: i32) -> i32 { return x; }
fn l_stub(x: i32) -> i32 { return x; }
fn m_stub(x: i32) -> i32 { return x; }
fn n_stub(x: i32) -> i32 { return x; }
fn o_stub(x: i32) -> i32 { return x; }
fn p_stub(x: i32) -> i32 { return x; }
fn q_stub(x: i32) -> i32 { return x; }

fn r_fn(x: i32) -> i32 { return x; }

fn g_fn() -> i32 {
    var a: [42]i32 = [0, ..];
    var b: [10]i32 = [0, ..];
    var c: [10]i32 = [0, ..];
    var d: [10]i32 = [0, ..];
    var e: [1]i32 = [0];
    return a[0] + b[0] + c[0] + d[0] + e[0];
}

fn main() -> i32 {
    var bad: i32 = 0;
    bad += f(3);
    if (g_fn() != 0) { bad += 1; }
    if (fp_stub(42) != 42) { bad += 1; }
    if (h_stub(10) != 10) { bad += 1; }
    if (i_stub(42) != 42) { bad += 1; }
    if (j_stub(42) != 42) { bad += 1; }
    if (k_stub(10) != 10) { bad += 1; }
    if (l_stub(10) != 10) { bad += 1; }
    if (m_stub(10) != 10) { bad += 1; }
    if (n_stub(10) != 10) { bad += 1; }
    if (o_stub(10) != 10) { bad += 1; }
    if (p_stub(10) != 10) { bad += 1; }
    if (q_stub(10) != 10) { bad += 1; }
    if (r_fn(7) != 7) { bad += 1; }
    var tdv: td = [1, 2, 3];
    if (tdv[0] + tdv[1] + tdv[2] != 6) { bad += 1; }
    return bad;
}
