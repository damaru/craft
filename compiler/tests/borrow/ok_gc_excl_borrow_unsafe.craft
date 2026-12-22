// mode: run
// q: Q122
// ISS-210: inside `unsafe`, the direct exclusive forms of gc-managed data are
// the unchecked route §11.4 names, so the same constructs that are E001 in safe
// code are accepted here: the handle `^g`, the pointee `^*g` and a field
// `^g.x`.  (The range-view form `^g[..]` is accepted by the checker too; its
// lowering is not exercised here.)
struct S { x: i32 }
fn excl_handle(g: gc(i32)) -> void {
    unsafe { var m: mut(i32) = ^g; *m = 1; }
}
fn excl_pointee(g: gc(i32)) -> void {
    unsafe { var m: mut(i32) = ^*g; *m = 1; }
}
fn excl_field(g: gc(S)) -> void {
    unsafe { var m: mut(i32) = ^g.x; *m = 1; }
}
fn main() -> i32 { return 0; }
