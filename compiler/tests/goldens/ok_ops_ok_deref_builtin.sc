// dump: hir
// q: Q120 Q122
fn d_ref(r: ref(_, i32)) -> i32 { return *r; }
fn d_mut(m: mut(_, i32)) -> i32 { return *m; }
fn d_own(o: own(i32)) -> i32 { return *o; }
fn d_gc(g: gc(i32)) -> i32 { return *g; }
fn d_ptr(p: ptr i32) -> i32 { return *p; }
fn d_const_ptr(p: ptr const i32) -> i32 { return *p; }
