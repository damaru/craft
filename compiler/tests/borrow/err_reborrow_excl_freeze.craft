// q: Q122 Q124
// expect: E001 line 10
// §10.4: an exclusive reborrow `^m` of `m: mut(i32)` adds a Mut loan on `*m`
// that freezes `m`: any access to `m` or `*m` while the reborrow `q` is live
// is E001. Reading `*m` below conflicts with `q`, which is used afterwards.
fn excl_reborrow_freeze() -> i32 {
    var x: i32 = 1;
    var m: mut(i32) = ^x;
    const q: mut(i32) = ^m;
    const y: i32 = *m;
    *q = 3;
    return y;
}
fn main() -> i32 { return 0; }
