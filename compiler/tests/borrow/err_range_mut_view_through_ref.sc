// q: Q106 Q139
// A range-index base of type `ref(mut([4]i32))` is reached through a shared
// borrow, so the view it yields is a shared `slice`: taking it as `slice_mut`
// would write through the `ref` (spec/borrow-checker.md §10.4).  The `^r[..]`
// form below is rejected explicitly; the plain form must not mint the same
// view silently.
// expect: E300 line 10
// expect: E003 line 15
fn implicit(r: ref(mut([4]i32))) -> i32 {
    var v: slice_mut(_, i32) = r[..];
    v[0] = 7;
    return v[0];
}
fn explicit(r: ref(mut([4]i32))) -> i32 {
    var v: slice_mut(_, i32) = ^r[..];
    v[0] = 7;
    return v[0];
}
fn main() -> i32 { return 0; }
