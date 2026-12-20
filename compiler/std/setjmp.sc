// ============================================================================
// STATUS: EARLY DRAFT — verified with `safec check` only (NOT runtime-tested).
// This file MUST be reviewed and runtime-tested once M6 lowers std/setjmp.sc
// (SI-036, spec/errors.md §5).
//
// Spec:         spec/lib/setjmp.md, spec/errors.md §5
// Bindings:     target capability `c_setjmp` (<setjmp.h>)
// Revisit for:  M6 lowering & E407 tests (see spec/proposals/setjmp-auto-volatile-address-taken.md).
//
// REVISIT-M7-RULES: none (strictly `unsafe`, excluded from contracts/proofs per spec/rules.md §C.5).
// ============================================================================

// Compiler-provided storage-only type: Zeroable, not Copy, not Send, not Sync, no Drop.
pub struct JmpBuf;

// Compiler intrinsics lowered inline to C99 setjmp(buf->b) / longjmp(buf->b, val).
pub unsafe fn setjmp(buf: ^JmpBuf) -> c_int;
pub unsafe fn longjmp(buf: &JmpBuf, val: c_int) diverges;
