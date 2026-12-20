// mode: run
// q: Q63 Q111
// spec/language.md §3.1 gives align(N) the meaning "alignment at least N"
// and packed "no padding between fields": the two are independent, so
// `pragma(packed)` written after `pragma(align(16))` must keep the 16.
// It used to reset the stored alignment to 0, which `--dump-layout-checks`
// reported as `align = 1`; these compile-time assertions are what that
// regression breaks.
use m = include("../../std/meta.sc");

pragma(align(16))
pragma(packed)
struct S { a: u8, b: u32 }

m.static_assert(alignof(S) == 16, "packed must not discard align(16)");
m.static_assert(sizeof(S) == 16, "size rounds up to the requested alignment");

fn main() -> i32 { return 0; }
