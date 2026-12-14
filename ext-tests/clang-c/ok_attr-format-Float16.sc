// source: refs/rust/src/llvm-project/clang/test/Sema/attr-format-Float16.c
// tags: sema
// review: ok
// c-note: upstream expects a warning that a format-attribute function is
// not variadic, and warnings that %f with a _Float16 argument mismatches.
// SafeC has no _Float16 type (f16 is a reserved name, E114), no format
// attribute and no varargs function definitions here, so: _Float16 becomes
// f64, `b` becomes (str, f64) -> void, and calls pass a plain f64 literal
// (the float16-to-double mismatch warning cannot be expressed). `a` is
// dropped as a varargs definition; a variadic-shaped call is not kept.
// Added main returning 0 (upstream is -fsyntax-only, no main).
fn b(fmt: i32, val: f64) -> void {
    if (val != 1.0) { }
}

fn call_no_default_promotion() -> void {
    b(1, 1.0);
}

fn main() -> i32 {
    call_no_default_promotion();
    return 0;
}
