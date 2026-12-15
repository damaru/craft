// expect: E400 line 11 col 10
// expect: E400 line 12 col 14
// q: Q23 Q58
// ISS-216 (AC-11.x): the explicit forms `(*p).x` and `(*p).get()` are
// accepted inside `unsafe` (ok_ptr_deref_explicit) and rejected outside it
// with E400, the one gate on the dereference itself.
struct S { x: i32 }
fn S.get(self: &S) -> i32 { return self.x; }
fn f(p: ptr(S)) -> i32 {
    var v: i32 = 0;
    v = (*p).x;
    v = v + (*p).get();
    v = v + unsafe { (*p).x };
    return v;
}
