// expect: E400 line 10 col 43
// expect: E400 line 11 col 41
// expect: E400 line 12 col 47
// expect: E400 line 13 col 55
// q: Q83
// §4.8, §12.3: a conversion between a raw pointer and an integer, between
// distinct raw pointer types, or that removes `const` requires `unsafe`, and
// is E400 outside one.  `&x as ptr T` is an address-to-pointer cast and stays
// safe (it is not an integer-to-pointer conversion).
fn from_int(n: i64) -> ptr i32 { return n as ptr i32; }
fn to_int(p: ptr i32) -> u64 { return p as u64; }
fn to_other(p: ptr i32) -> ptr i64 { return p as ptr i64; }
fn drop_const(p: ptr const i32) -> ptr i32 { return p as ptr i32; }
fn addr(x: i32) -> ptr i32 { return (&x) as ptr i32; }
