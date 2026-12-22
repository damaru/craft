// expect: E400 line 10 col 42
// expect: E400 line 11 col 42
// expect: E400 line 12 col 51
// expect: E400 line 15 col 5
// q: Q34
// §7.3: pointer arithmetic on a raw pointer requires `unsafe`; §7.1 makes
// pointer ordering allowed only inside `unsafe` too.  Both are E400 outside
// one (§12.4, §12.3).  Pointer equality stays safe, and the address-to-pointer
// cast that makes the pointer is not the unsafe operation.
fn add(p: ptr i32) -> ptr i32 { return p + 1; }
fn sub(p: ptr i32) -> ptr i32 { return p - 2; }
fn cmp(p: ptr i32, q: ptr i32) -> bool { return p < q; }
fn inc(a: [4]i32) -> ptr i32 {
    var p: ptr i32 = (&a[0]) as ptr i32;
    p += 1;
    return p;
}
fn eq_ok(p: ptr i32, q: ptr i32) -> bool { return p == q; }
