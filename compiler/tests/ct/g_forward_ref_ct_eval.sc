// dump: consts
// Deviation from d45's `err_forward_ref_ct_eval`: compile-time evaluation of
// an item declared later is not an error in this implementation.  The E200
// 'declared later' note hangs off resolve_path's seq argument and every
// caller passes UINT32_MAX, so an earlier `const` sees a later `comptime fn` and
// the value folds normally.  The fixture records that.
const A: i32 = f();
comptime fn f() -> i32 { return 2; }
const B: i32 = A + 1;
fn main() -> i32 { return B; }
