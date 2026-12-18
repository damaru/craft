// q: Q155 Q124
// While the exclusive borrow derived from `^g` is live, the guard `g` cannot
// be moved: moving it is E001.
// expect: E001 line 24 col 27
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
fn f(var g: Guard(i32)) -> i32 {
    const m: mut(i32) = ^g;
    const h: Guard(i32) = g;
    return *m + h.inner;
}

fn main() -> i32 {
    return 0;
}
