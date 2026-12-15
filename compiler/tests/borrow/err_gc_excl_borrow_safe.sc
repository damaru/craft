// q: Q122
// expect: E001 line 12
// expect: E001 line 15
// expect: E001 line 20
// expect: E001 line 23
// ISS-210: §10.4/§11.4 make every exclusive access to gc-managed data in safe
// code E001 -- the handle `^g`, the pointee `^*g`, a projection `^g.x` and an
// exclusive range view `^g[..]` alike, even when the handle binding is `var`.
// The diagnostic names the `unsafe` requirement; inside `unsafe` they are the
// unchecked route and are accepted (ok_gc_excl_borrow_unsafe.sc).
fn excl_handle(g: gc(i32)) -> void {
    var m: mut(i32) = ^g;
}
fn excl_pointee(g: gc(i32)) -> void {
    var m: mut(i32) = ^*g;
}
struct S { x: i32 }
fn excl_field(g: gc(S)) -> void {
    var h: gc(S) = g;
    var m: mut(i32) = ^h.x;
}
fn excl_range(g: gc([4]i32)) -> void {
    var s: slice_mut(i32) = ^g[..];
}
fn main() -> i32 { return 0; }
