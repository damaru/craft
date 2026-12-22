// expect: E400 line 10 col 12
// expect: E400 line 13 col 12
// expect: E400 line 16 col 5
// q: Q83 Q120
// §12.3 lists dereferencing a raw pointer, not only writing through one, as an
// `unsafe` operation; a read outside an `unsafe` block is E400 (§12.4).  The
// write stays a single E400 too: the gate is at the deref, so `place_ok` in
// assign.c never adds a second report for the same pointer.
fn get(p: ptr(i32)) -> i32 {
    return *p;
}
fn get_const(p: ptr(const(i32))) -> i32 {
    return *p;
}
fn set(p: ptr(i32)) -> void {
    *p = 5;
}
struct S { x: i32 }
fn get_field(p: ptr(i32)) -> i32 {
    unsafe { return *p; }
}
