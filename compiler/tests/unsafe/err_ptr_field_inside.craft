// expect: E200 line 9 col 22
// expect: E200 line 12 col 26
// q: Q23 Q58 Q206
// ISS-216 (AC-11.z): `p.x` and `p.m()` on a raw pointer are E200 even inside
// `unsafe`, and the diagnostic names the explicit `(*p).x` / `(*p).m()` fix.
struct S { x: i32 }
fn S.get(self: &S) -> i32 { return self.x; }
fn f(p: ptr(S)) -> i32 {
    return unsafe { p.x };
}
fn g(p: ptr(S)) -> i32 {
    return unsafe { p.get() };
}
