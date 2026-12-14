// source: refs/rust/src/llvm-project/clang/test/Sema/xray-log-args-oob.c
// tags: sema xray
// review: ok
// c-note: upstream is -verify -std=c11: foo(int) with
// __attribute__((xray_log_args(1))) is accepted (one int parameter,
// index 1 in range), the same attribute on struct a is an
// expected-warning (only applies to functions and ObjC methods), and
// fop(void) with (1), foq(void) with (-1) and fos(void) with (0) are
// expected-errors (parameter 1 out of bounds). SafeC has no
// __attribute__((xray_log_args(...))) at all, so an ok_ file must be
// well formed while keeping the shape: the attribute is dropped
// everywhere, struct a becomes a plain struct Sxla { x: i32 }, the
// accepted foo keeps its single int parameter, and the three
// expected-error cases keep their names and parameter shapes as plain
// functions (the illegal out-of-bounds arguments are removed, not
// reproduced; the argument values 1 / -1 / 0 are recorded here).
// main is added for run mode; the C test has none.
struct Sxla { x: i32 }
fn foo(a: i32) -> void { }
fn fop() -> void { }
fn foq() -> void { }
fn fos() -> void { }
fn main() -> i32 {
    var v: Sxla = Sxla { x: 3 };
    foo(1);
    fop();
    foq();
    fos();
    if (v.x != 3) { return 1; }
    return 0;
}
