// source: refs/rust/src/llvm-project/clang/test/Sema/x86-diag-excessive-regsave.c
// tags: sema x86
// review: ok
// c-note: upstream is -fsyntax-only -verify in three configurations
// (plain, -DNO_CALLER_SAVED_REGISTERS=1, and -DGPRONLY=1 with SSE/MMX
// features off): the plain configuration expects a warning that a
// function with attribute no_caller_saved_registers (and the interrupt
// function) calls foo, which lacks that attribute; the other two
// configurations expect no diagnostics. SafeC has neither attribute,
// so both are dropped and the expected-warning expectations are
// dropped with them (an ok_ file must check clean, keeping the plain
// configuration's shape: foo called from both functions). void*
// parameters do not lower to a ptr param (local/global ptr and null
// to a ptr param do not lower), so void* flattens to an i32 descriptor
// and foo becomes an i32 stub returning its argument. The
// NO_CALLER_SAVED_REGS/GPRONLY #if dimensions fold to this single
// representative shape. main is added for run mode (the C test has
// none) and calls both functions with 0.
fn foo(arg: i32) -> i32 { return arg; }
fn no_caller_saved_registers(arg: i32) -> i32 { return foo(arg); }
fn interrupt(arg: i32) -> i32 { return foo(arg); }
fn main() -> i32 {
    if (no_caller_saved_registers(0) != 0) { return 1; }
    if (interrupt(0) != 0) { return 1; }
    return 0;
}
