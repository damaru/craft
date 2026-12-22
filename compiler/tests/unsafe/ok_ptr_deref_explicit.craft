// q: Q23 Q58
// ISS-216 (language.md §7.2): a raw pointer never auto-dereferences, so
// field access and method calls go through an explicit `*`, and `p[i]` is the
// built-in raw-pointer index `*(p + i)` allowed inside `unsafe`.  This is the
// accept side: `(*p).x`, `(*p).m()`, `p[i]` read and write, `p[i].x`, and
// `p[i] += e`.
struct S { x: i32 }
fn S.get(self: &S) -> i32 { return self.x; }
fn f(p: ptr(S), q: ptr(i32)) -> i32 {
    unsafe {
        (*p).x = 1;
        p[0].x = 2;
        q[1] = 3;
        q[1] += 4;
        return (*p).get() + p[0].x + q[1];
    }
}
