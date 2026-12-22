// mode: run
// q: Q155
// M4b B25: `Deref(Guard(T), T)` and `DerefMut(Guard(T), T)` as generic
// satisfactions, and `*g` on a generic guard type.
struct Guard(T: type) { inner: T }

fn guard_deref(T: type, self: ref(Guard(T))) -> ref(T) { return &self.inner; }
fn guard_deref_mut(T: type, self: mut(Guard(T))) -> mut(T) {
    var g: mut(Guard(T)) = self;
    return ^g.inner;
}

fn Guard(T: type).size() -> usize { return 1; }

satisfy(T: type) Deref(Guard(T), T) { const deref = guard_deref; }
satisfy(T: type) DerefMut(Guard(T), T) { const deref_mut = guard_deref_mut; }

fn read(g: Guard(i32)) -> i32 {
    return *g;
}

fn main() -> i32 {
    return 0;
}
