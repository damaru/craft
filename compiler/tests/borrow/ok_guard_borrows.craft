// mode: run
// exit: 4
// q: Q155 Q122
// Deref/Must guards (Q155): `&g` and `^g` on a guard derive a shared or
// exclusive borrow of its target through the Deref/DerefMut calls; the
// shared read and the exclusive write both end before the guard is used or
// dropped again.
pragma(no_copy)
struct Guard(T: type) { inner: T }

fn guard_deref(T: type, self: ref(Guard(T))) -> ref(T) {
    return &self.inner;
}

fn guard_deref_mut(T: type, self: mut(Guard(T))) -> mut(T) {
    var g: mut(Guard(T)) = self;
    return ^g.inner;
}

fn guard_drop(T: type, self: mut(Guard(T))) -> void { }

satisfy(T: type) Deref(Guard(T), T) { const deref = guard_deref; }
satisfy(T: type) DerefMut(Guard(T), T) { const deref_mut = guard_deref_mut; }
satisfy(T: type) Drop(Guard(T)) { const drop = guard_drop; }
fn read_shared(g: Guard(i32)) -> i32 {
    const r: ref(i32) = &g;
    const y: i32 = *r + *g;
    drop(g);
    return y;
}

fn write_excl(var g: Guard(i32)) -> i32 {
    const m: mut(i32) = ^g;
    *m = 2;
    return *g;
}

fn main() -> i32 {
    return read_shared(Guard { inner: 1 }) + write_excl(Guard { inner: 2 });
}
