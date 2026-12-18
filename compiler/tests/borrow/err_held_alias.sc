// q: Q205
// expect: E001 line 22
// Q205: `Held(a, T)` is treated like `mut(a, T)` for loans, so building a
// second exclusive view over the same buffer while the first view's `Held`
// lifetime still holds its mutable loan is E001 (the split API exists to make
// the two views disjoint before either one is used).
struct ViewMut(a: lifetime, T: type) {
    held: Held(a, T),
    base: ptr(T),
    len: usize,
}

fn from_buf(a: lifetime, T: type, b: mut(a, [4]T)) -> ViewMut(a, T) {
    return unsafe {
        ViewMut(a, T) { held: Held(a, T) {}, base: unreachable(), len: 4 }
    };
}

fn alias_two_views() -> i32 {
    var buf: [4]i32 = [1, 2, 3, 4];
    const v1: ViewMut(_, i32) = from_buf(^buf);
    const v2: ViewMut(_, i32) = from_buf(^buf);
    return v1.len as i32 + v2.len as i32;
}

fn main() -> i32 { return 0; }
