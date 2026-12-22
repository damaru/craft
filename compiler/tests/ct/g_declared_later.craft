// Q118 source order: an earlier item may name a later one.  The resolver
// runs in passes, so `A` sees `B`; a `const` is evaluated on demand when
// its value is first needed, not in declaration order.
// Deviation from d37's `err_declared_later`: no error is produced.  The
// E200 'declared later; compile-time code sees items in source order'
// note is reachable only from resolve_path's seq argument, and every
// caller passes UINT32_MAX, so that rule is currently dead code -- see
// the commit message.
const A: i32 = B + 1;
const B: i32 = 2;
fn main() -> i32 { return A; }
