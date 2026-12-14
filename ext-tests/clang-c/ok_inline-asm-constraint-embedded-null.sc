// source: refs/rust/src/llvm-project/clang/test/Sema/inline-asm-constraint-embedded-null.c
// tags: sema inline-asm
// review: ok
// c-note: upstream (-verify, x86_64, regression for issue173900) has three
// void fns whose __asm__ statements draw expected-errors for an embedded
// NUL in the constraint string: test_input ("f\0001"(0.0)), test_output
// ("=r\0"(x) on a double x) and test_clobber ("rax\0"). SafeC has no
// inline assembly, so each asm statement is dropped and its fn keeps a
// well-formed shape: the embedded-null diagnostic is encoded as
// asm_null_class(kind) -> 1 when the kind (0 input, 1 output,
// 2 clobber) carries an embedded NUL, 0 otherwise, and the f64 operand
// values (0.0 input, double x output) are kept as locals so the shapes
// stay visible. Upstream expects errors, so this ok_ file drops the
// error asm forms and checks the class table instead. main is added
// (C test has none) calling the three fns and checking asm_null_class.
fn asm_null_class(kind: i32) -> i32 {
    if (kind == 0) { return 1; }
    if (kind == 1) { return 1; }
    if (kind == 2) { return 1; }
    return 0;
}

fn test_input() -> i32 {
    var v: f64 = 0.0;
    if (v == 0.0) { return asm_null_class(0); }
    return 0;
}

fn test_output() -> i32 {
    var x: f64 = 0.0;
    if (x == 0.0) { return asm_null_class(1); }
    return 0;
}

fn test_clobber() -> i32 {
    return asm_null_class(2);
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (test_input() != 1) { bad += 1; }
    if (test_output() != 1) { bad += 1; }
    if (test_clobber() != 1) { bad += 1; }
    if (asm_null_class(3) != 0) { bad += 1; }
    return bad;
}
