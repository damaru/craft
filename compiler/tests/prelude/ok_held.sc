// mode: run
// q: Q205
// Held(a, T) as a field type of a generic struct type-checks: the prelude
// marker names the exclusive right for `a` with no borrow field, so `a` is
// used by a field (no E332 on the struct or on the prelude Held itself) and
// the lifetime argument elaborates (no E308 in ty_elab's argument filling).
struct ViewMut(a: lifetime, T: type) {
    held: Held(a, T),
    base: ptr(T),
    len: usize,
}

fn len_of(a: lifetime, T: type)(v: ref(ViewMut(a, T))) -> usize {
    return v.len;
}

fn main() -> i32 { return 0; }
