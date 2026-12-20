// mode: run
// q: Q205
// Q205/§10.6: `Held(a, T)` has no data and no drop, so a view struct whose
// only special field is `Held(a, T)` needs no destructor and can be consumed
// or dropped at scope exit without a Drop obligation. Its lifetime slot is
// still tracked for loans and variance.
struct ViewMut(a: lifetime, T: type) {
    held: Held(a, T),
    base: ptr(T),
    len: usize,
}

fn make(a: lifetime, T: type, p: ptr(T), n: usize) -> ViewMut(a, T) {
    return unsafe { ViewMut(a, T) { held: Held(a, T) {}, base: p, len: n } };
}

fn consume(a: lifetime, T: type, v: ViewMut(a, T)) -> usize {
    return v.len;
}

fn run(a: lifetime, T: type, p: ptr(T)) -> usize {
    const v: ViewMut(a, T) = make(p, 4);
    return consume(v);
}

fn main() -> i32 { return 0; }
