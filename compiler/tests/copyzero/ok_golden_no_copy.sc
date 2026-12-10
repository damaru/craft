// dump: hir
// q: Q77 Q184
// A pragma(no_copy) struct is move-only (Q184); a struct holding it is
// non-Copy because of its part.  Both reads below should be `move`.
pragma(no_copy)
struct Gen { s: u64 }
struct Holder { g: Gen }
fn reads(a: Gen, h: Holder) -> u64 {
    const x = a;
    const y = h;
    return 0;
}
