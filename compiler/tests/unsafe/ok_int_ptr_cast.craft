// q: Q83
// The accept side of E400 for the unsafe conversions of §4.8: integer to
// pointer, pointer to integer, distinct pointer types and const removal are
// allowed inside `unsafe`.  `&x as ptr T` and widening `ptr T` to
// `ptr const T` need no `unsafe`, and `unbox` and `raw_ptr` are safe calls.
fn from_int(n: i64) -> ptr i32 {
    unsafe { return n as ptr i32; }
}
fn to_int(p: ptr i32) -> u64 {
    unsafe { return p as u64; }
}
fn to_other(p: ptr i32) -> ptr i64 {
    unsafe { return p as ptr i64; }
}
fn drop_const(p: ptr const i32) -> ptr i32 {
    unsafe { return p as ptr i32; }
}
fn addr(x: i32) -> ptr i32 { return (&x) as ptr i32; }
fn add_const(p: ptr i32) -> ptr const i32 { return p as ptr const i32; }
fn unboxed() -> i32 {
    const p: own(i32) = box(7);
    return unbox(p);
}
fn raw(a: [4]i32) -> ptr i32 { return raw_ptr(a); }
