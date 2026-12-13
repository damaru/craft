// q: Q120 Q122
// A deep-`const` own(T) and a const raw-pointer pointee are not exclusive
// places.  `^*p` on `const p: own(S)` is `^p`, which needs `var p`
// (spec/borrow-checker.md §10.4 deref-borrowing, §10.1 deep const), and a
// `ptr const T` pointee is read-only (§4.2).
// expect: E003 line 11
// expect: E003 line 15
struct S { x: i32 }
fn const_own() -> i32 {
    const p: own(S) = box(S { x: 1 });
    const m: mut(S) = ^*p;
    return (*m).x;
}
fn const_pointee(p: ptr const own(i32)) -> i32 {
    const m: mut(i32) = ^*p;
    return *m;
}
fn main() -> i32 { return 0; }
