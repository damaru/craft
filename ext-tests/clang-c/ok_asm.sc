// source: refs/rust/src/llvm-project/clang/test/Parser/asm.c
// tags: parser
// review: ok
// c-note: upstream verifies inline-asm parsing (empty clobber list in f1; in
// f2 the expected-errors for undeclared operands a/b and a warning for the
// gnu::deprecated attribute on an asm statement; an empty asm label on a,
// a bare __asm with no '(' at file scope, a wide-string asm variable, missing
// or non-string asm arguments, a missing ';' after top-level asm, and a
// final unterminated asm string). SafeC has no inline assembly, so every asm
// form is dropped: f1 and f2 keep their names with empty bodies (the
// undeclared-operand errors disappear with the asm), a keeps its definition
// with an empty body and no asm label, and all the malformed top-level asm
// forms (bare, wide, argument-less, unterminated) are omitted entirely
// because they have no well-formed SafeC shape. ok_ must check clean, so the
// expected-error forms are not reproduced. main is added for the run-mode
// area (the C test has none) and calls f1, f2 and a.
fn f1() -> void {
}

fn f2() -> void {
}

fn a() -> void {
}

fn main() -> i32 {
    f1();
    f2();
    a();
    return 0;
}
