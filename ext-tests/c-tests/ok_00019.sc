// source: refs/c-testsuite/tests/single-exec/00019.c
// tags: portable c89
// review: ok
// c-note: the five-fold s.p->p->p->p->p->x chain is written with intermediate
// pointer variables, since SafeC cannot nest the dereferences
struct S { p: ptr S, x: i32 }
fn main() -> i32 { unsafe {
    var s: S = S { p: null, x: 0 };
    s.x = 0;
    s.p = (&s) as ptr S;
    var q1: ptr S = s.p;
    var q2: ptr S = (*q1).p;
    var q3: ptr S = (*q2).p;
    var q4: ptr S = (*q3).p;
    var q5: ptr S = (*q4).p;
    return (*q5).x;
} }
