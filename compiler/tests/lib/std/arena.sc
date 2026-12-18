// std/arena.sc -- test-local conformance stub of std/arena for the M5
// gc/arena diagnostics (spec/lib/arena.md; M8 owns the real unit).  Only
// the signatures and naming needed by gcroots_run's Arena.alloc /
// Arena.alloc_slice rules are present; the bodies trap.
pub struct Arena { cap: usize }

pub fn Arena.new(cap: usize) -> Arena {
    return Arena { cap: cap };
}

pub fn Arena.alloc(T: type, a: lifetime, self: ref(a, Arena), val: T) -> mut(a, T) {
    return unreachable();
}

pub fn Arena.alloc_slice(T: type, a: lifetime, self: ref(a, Arena), n: usize) -> slice_mut(a, T)
    where Zeroable(T) {
    return unreachable();
}

pub fn Arena.reset(self: ^Arena) -> void {
    unreachable();
}
