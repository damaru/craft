// expect: E116 line 10
// d40's subject is a provided unit whose intrinsic has no implementation.
// A conformance fixture cannot reach that branch: a bodiless declaration is
// only legal in a toolchain unit (`unit->provided`), where every name the
// compiler ships is registered.  `err_intrinsic_missing` therefore asserts the
// gate itself -- a bodiless `fn` outside the toolchain is E116, so an
// unimplemented intrinsic cannot be smuggled in as a local declaration.  The
// remaining branch (`E601: compile-time function 'x' has no implementation`,
// expand_call.c) is unreachable from tests; recorded in the commit message.
pub fn magic() -> i32;
