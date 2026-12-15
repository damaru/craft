// q: Q23 Q58
// ISS-216: `p[i]` and `(*p)` on a `ptr(const(T))` read as `T` inside
// `unsafe`; only a write or exclusive borrow is E003.
fn f(p: ptr(const(i32))) -> i32 {
    return unsafe { p[0] + (*p) };
}
