// source: refs/rust/src/llvm-project/clang/test/Sema/arm64-inline-asm.c
// tags: sema aarch64
// review: ok
// c-note: upstream checks inline-asm constraint handling on arm64: the "z"
// constraint with %x0/%w0 modifiers must match the operand size (the last
// foo asm warns about a size mismatch), and test_clobber_conflict's register
// variables conflict with the "%x1" clobber (two expected-errors). SafeC has
// no inline asm at all, so each asm statement becomes a plain stub call
// recording its shape: asm_use_z64 ("%0" with a 64-bit 0LL operand),
// asm_use_x0 ("%x0", 64-bit), asm_use_w0 ("%w0", 32-bit) and asm_use_z_any
// ("%0" with a 32-bit operand, the warned shape, kept well formed). The
// register-variable declaration `register long x asm("x1")` and the clobber
// lists have no SafeC spelling, so test_clobber_conflict becomes two stub
// calls asm_clobber_in(x) / asm_clobber_out(x) over an ordinary local, which
// reproduce the operand/clobber shapes without the conflict diagnostics.
// The `z` constraint name is kept in the stub names. main is added (the C
// test has none) and calls both functions.
fn asm_use_z64(v: c_longlong) -> void {
}

fn asm_use_x0(v: c_longlong) -> void {
}

fn asm_use_w0(v: i32) -> void {
}

fn asm_use_z_any(v: i32) -> void {
}

fn asm_clobber_in(x: c_long) -> void {
}

fn asm_clobber_out(x: c_long) -> void {
}

fn foo() -> void {
    asm_use_z64(0);
    asm_use_x0(0);
    asm_use_w0(0);
    asm_use_z_any(0);
}

fn test_clobber_conflict() -> void {
    var x: c_long = 0;
    asm_clobber_in(x);
    asm_clobber_out(x);
}

fn main() -> i32 {
    foo();
    test_clobber_conflict();
    return 0;
}
