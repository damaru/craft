// std/setjmp.sc -- test-local conformance stub of the compiler-provided unit
// for the M5 E407 fixtures.  The real unit and its C lowering arrive with M6;
// the declarations here are the spec's (spec/lib/setjmp.md): JmpBuf is an
// intrinsic type declaration, setjmp and longjmp are unsafe intrinsics.
pub struct JmpBuf;

pub unsafe fn setjmp(buf: ^JmpBuf) -> c_int;
pub unsafe fn longjmp(buf: &JmpBuf, val: c_int) diverges;
