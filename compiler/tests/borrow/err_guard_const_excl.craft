// q: Q155 Q122
// `^g` needs a `var` binding and DerefMut (Q155): an exclusive borrow of an
// immutable guard parameter is rejected (M3 reports E003 for an immutable
// place; §7.2 allows E001 or E003 for this rule).
// expect: E003 line 24 col 25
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
fn f(g: Guard(i32)) -> i32 {
    const m: mut(i32) = ^g;
    return *m;
}

fn main() -> i32 {
    return 0;
}
