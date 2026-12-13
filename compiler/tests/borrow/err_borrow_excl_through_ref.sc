// q: Q122
// A `mut` must not be derived from a shared view.  `p: ref(S)` shares `s`
// with the whole program, so `^p.x` would make `s` shared-borrowed and
// exclusively borrowed at once (spec/borrow-checker.md §10.4: "Writing
// through a ref(T) borrow is error E003").
// expect: E003 line 12
// expect: E003 line 18
struct S { x: i32 }
fn through_var_ref() -> i32 {
    var s: S = S { x: 1 };
    var p: ref(S) = &s;
    const m: mut(i32) = ^p.x;
    return *m;
}
fn through_const_ref() -> i32 {
    var s: S = S { x: 1 };
    const p: ref(S) = &s;
    const q: mut(i32) = ^p.x;
    return *q;
}
fn main() -> i32 { return 0; }
