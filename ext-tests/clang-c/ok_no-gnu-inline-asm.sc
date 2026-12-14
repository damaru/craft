// source: refs/rust/src/llvm-project/clang/test/Parser/no-gnu-inline-asm.c
// tags: parser
// review: fixed ISS-173 foo1 is only read, so it became an item-level const
// c-note: upstream is a parse battery for -fno-gnu-inline-asm: the asm
// statements with operands are expected errors ("GNU-style inline assembly
// is disabled"), while empty/whitespace asm and asm labels are OK. SafeC
// has no asm statement at all, so every asm form is dropped, keeping only
// the declarations the C file makes: foo (the asm-labelled function) as a
// plain void fn, foo1 as an int variable, and f with its two long long
// locals, the volatile asm with output/input operands removed and the
// empty asm removed. SafeC rejects a local shadowing an item (E201), so the
// C local `foo` is renamed `fool`. main is added for run mode (C has none).
fn foo() -> void {
}

const foo1: i32 = 0;

fn f() -> void {
    var fool: c_longlong = 0;
    var bar: c_longlong = 0;
    if (fool != bar) {
        return;
    }
}

fn main() -> i32 {
    foo();
    f();
    return foo1;
}
