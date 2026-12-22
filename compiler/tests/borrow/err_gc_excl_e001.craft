// q: Q122
// expect: E001 line 6
// §10.4/§11.4: forming `^g` on a `gc(T)` value in safe code is E001; only
// `&g` is permitted there (inside `unsafe` it is the unchecked route).
fn excl(g: gc(i32)) -> void {
    var m: mut(i32) = ^g;
    *m = 1;
}
fn main() -> i32 { return 0; }
