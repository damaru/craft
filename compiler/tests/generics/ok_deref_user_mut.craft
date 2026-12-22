// q: Q155
// M4b B25: a user `Deref`/`DerefMut` pair, used through `*w`.
struct Wrap { inner: i32 }

fn wrap_deref(self: ref(Wrap)) -> ref(i32) { return &self.inner; }
fn wrap_deref_mut(self: mut(Wrap)) -> mut(i32) {
    var w: mut(Wrap) = self;
    return ^w.inner;
}

satisfy Deref(Wrap, i32) { const deref = wrap_deref; }
satisfy DerefMut(Wrap, i32) { const deref_mut = wrap_deref_mut; }

fn read(w: Wrap) -> i32 {
    return *w;
}

fn main() -> i32 {
    return 0;
}
