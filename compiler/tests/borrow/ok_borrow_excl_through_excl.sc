// mode: run
// q: Q122
// The same field borrow is legitimate when the path is exclusive: through a
// `var` own(T) (deep const has not frozen it) and through a `mut` reborrow.
struct S { x: i32 }
fn own_field() -> i32 {
    var p: own(S) = box(S { x: 1 });
    const m: mut(i32) = ^p.x;
    *m = 2;
    return *m;
}
fn mut_reborrow() -> i32 {
    var x: i32 = 1;
    var r: mut(i32) = ^x;
    const q: mut(i32) = ^r;
    *q = 3;
    return *q;
}
fn main() -> i32 { return 0; }
