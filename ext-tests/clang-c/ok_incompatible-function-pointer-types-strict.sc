// source: refs/rust/src/llvm-project/clang/test/Sema/incompatible-function-pointer-types-strict.c
// tags: sema
// review: ok
// c-note: upstream is -verify for -Wincompatible-function-pointer-types-
// strict: passing `int (*)(void)` where `enum E (*)(void)` is expected
// (fa(&a)) warns/errors in strict/hard configs, while passing noreturn b
// where `void (*)(void)` is expected (fb(&b)) is fine. SafeC fn pointers
// have no noreturn attribute and no enum-cast strictness, so the strict
// case cannot be spelled as a mismatched call (that would be E314/E300,
// not a warning); instead fa keeps the fn_a_t parameter type and the
// call site passes a same-signature shim returning the enum (a_e),
// keeping the shape well formed as the task requires. fb(&b) is kept
// verbatim in shape: b is a plain `() -> void` fn (noreturn dropped) and
// the infinite loop becomes `while (1 == 1)` guarded by a counter-free
// empty body so it is never reached in main (the parameter is only
// named, never called). Explicit discriminant A=-1 is dropped by the
// emitter (implicit order used). main is added (the C test has none).
enum E { A, B }

type fn_a_t = () -> E;
type fn_b_t = () -> void;

fn a() -> i32 { return 0; }
fn a_e() -> E { var r: E = E.A; if (a() == 9999) { r = E.B; } return r; }
fn b() -> void {
    var n: i32 = 0;
    while (1 == 1) {
        n += 1;
        if (n > 0) {
            break;
        }
    }
    return;
}

fn fa(x: fn_a_t) -> void {
    var r: E = x();
    var keep: i32 = r as i32;
    keep = r as i32;
    return;
}

fn fb(x: fn_b_t) -> void {
    var keep: i32 = 0;
    keep = 0;
    return;
}

fn baz() -> void {
    fa(a_e);
    fb(b);
    return;
}

fn main() -> i32 {
    baz();
    return 0;
}
