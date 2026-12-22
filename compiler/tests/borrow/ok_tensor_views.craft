// mode: run
// q: Q205
// Q205/§10.6: a tensor view struct holds `Held(a, T)` instead of a
// `slice_mut` field to record its exclusive right for `a` (the borrow
// checker treats `Held` like `mut(a, T)`). The split builds two disjoint
// views over one buffer inside `unsafe` (the range-disjointness contract,
// memory.md §3) and the caller uses them one after the other.
struct ViewMut(a: lifetime, T: type) {
    held: Held(a, T),
    base: ptr(T),
    stride: usize,
    len: usize,
}

fn split(a: lifetime, T: type)(v: ViewMut(a, T), mid: usize) -> (ViewMut(a, T), ViewMut(a, T)) {
    return unsafe {
        const lo: ViewMut(a, T) = ViewMut(a, T) {
            held: Held(a, T) {}, base: v.base, stride: v.stride, len: mid
        };
        const hi: ViewMut(a, T) = ViewMut(a, T) {
            held: Held(a, T) {}, base: v.base, stride: v.stride, len: v.len - mid
        };
        (lo, hi)
    };
}

fn consume(a: lifetime)(v: ViewMut(a, i32)) -> i32 {
    var s: i32 = 0;
    var i: usize = 0;
    while i < v.len {
        s = s + unsafe { *(v.base + i * v.stride) };
        i = i + 1;
    }
    return s;
}

fn use_views(a: lifetime, v: ViewMut(a, i32)) -> i32 {
    const (lo, hi) = split(v, 2);
    const first: i32 = consume(lo);
    const second: i32 = consume(hi);
    return first + second;
}

fn main() -> i32 { return 0; }
