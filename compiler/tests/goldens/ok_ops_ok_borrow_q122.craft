// dump: hir
// q: Q122
fn plain(x: i32) -> i32 {
    const r = &x;
    return *r;
}
fn mutable_place() -> i32 {
    var x: i32 = 1;
    const r = ^x;
    return *r;
}
fn ref_copy(r: ref(_, i32)) -> i32 {
    const s = &r;
    return *s;
}
fn mut_reborrow(m: mut(_, i32)) -> i32 {
    const s = &m;
    const first = *s;
    const t = ^m;
    return first + *t;
}
fn own_deref(o: own(i32)) -> i32 {
    const r = &o;
    return *r;
}
fn gc_deref(g: gc(i32)) -> i32 {
    const r = &g;
    return *r;
}
