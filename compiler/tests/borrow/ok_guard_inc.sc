// mode: run
// exit: 2
// q: Q155 Q81
// `*g = *g + 1` on a DerefMut guard: the place is formed after the right-hand
// side is evaluated (plan Open question 6), so the derived exclusive borrow
// of the assignment target does not conflict with the read on the right.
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
fn inc(var g: Guard(i32)) -> i32 {
    *g = *g + 1;
    return *g;
}

fn main() -> i32 {
    return inc(Guard { inner: 1 });
}
