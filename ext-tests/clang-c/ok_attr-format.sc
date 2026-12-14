// source: refs/rust/src/llvm-project/clang/test/Sema/attr-format.c
// tags: sema
// review: fixed c-note now records the null->nullfn and i->i2 renames
// c-note: upstream expects errors for out-of-bounds / wrong-type format
// parameters and warnings for non-variadic format functions. SafeC has no
// format attribute and cannot define varargs functions, so every
// declaration becomes a plain fn with its fixed parameters (str/format
// params become i32; va_list becomes i32), keeping the distinguishing
// arities (including the 7-param forward_fixed shape), and the struct
// with function-pointer fields keeps two i32 fields (member fn pointers
// do not lower). Calls use only well-typed in-range arguments; the
// null(0, (int*)0) error case and %s/int mismatch warning call are dropped
// (ptr-to-int nulls do not lower; no format checking exists). The C
// declarations `null` (a SafeC prelude name) and `i` (length 1) are renamed
// nullfn and i2. Added main returning 0 (upstream is -fsyntax-only, no main).
type xpto = i32;
type f3_ptr = (i32, i32) -> i32;

struct mystruct {
    printf: i32, printf2: i32,
}

fn a(x: i32) -> void {
}

fn b(x: i32) -> void {
}

fn c(x: i32, y: i32) -> void {
}

fn d(x: i32, y: i32) -> void {
}

fn e(x: i32, y: i32) -> void {
}

fn f(x: i32, y: i32) -> void {
}

fn g(x: i32, y: i32) -> void {
}

fn h(x: i32, y: i32) -> void {
}

fn i2(x: i32, y: i32) -> void {
}

fn j(x: i32, y: i32) -> void {
}

fn k(x: i32) -> void {
}

fn y(x: i32) -> void {
}

fn z(x: i32, y: i32) -> void {
}

fn rdar6623513_aux(len: i32, x: i32) -> i32 {
    return rdar6623513(0, 0, 0, len, x);
}
fn rdar6623513(aa: i32, bb: i32, cc: i32, dd: i32, ee: i32) -> i32 {
    return dd + ee;
}

fn a2(x: i32) -> void {
}

fn nullfn(i: i32, a: i32) -> void {
    if (a != 0) { }
}

fn callnull() -> void {
    nullfn(0, 0);
    nullfn(0, 0);
    nullfn(0, 0);
}

fn foo(fmt: i32) -> i32 {
    return fmt;
}

fn foo2(fmt: i32, va: i32) -> void {
    var t: i32 = foo(fmt);
    if (t != fmt) { }
}

fn foo3(fmt: i32) -> i32 {
    return fmt;
}

fn call_nonvariadic() -> void {
    d3(1, 123);
    d3(1, 123);
}

fn d3(x: i32, y: i32) -> void {
}

fn forward_fixed(fmt: i32, bb: i32, i: i32, j: i32, k: i32, l: f32, m: f64) -> void {
    var t: i32 = fmt + bb + i + j + k;
    if (t != 0) { }
}

fn main() -> i32 {
    if (rdar6623513_aux(5, 0) != 5) { return 1; }
    callnull();
    call_nonvariadic();
    return 0;
}
