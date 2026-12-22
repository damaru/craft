// dump: sir
// q: Q155
// A user `Deref`/`DerefMut` satisfaction lowers `*w` and `*w = v` to calls of
// `deref`/`deref_mut`; the borrow of the wrapper that forms the call carries
// the `deref-call` loan flavor (language §7.5, Q155).
struct Wrap { inner: i32 }

fn wrap_deref(self: ref(Wrap)) -> ref(i32) {
    return &self.inner;
}

fn wrap_deref_mut(self: mut(Wrap)) -> mut(i32) {
    var w: mut(Wrap) = self;
    return ^w.inner;
}

satisfy Deref(Wrap, i32) { const deref = wrap_deref; }
satisfy DerefMut(Wrap, i32) { const deref_mut = wrap_deref_mut; }

fn read(w: Wrap) -> i32 {
    return *w;
}

fn write() -> i32 {
    var w: Wrap = Wrap { inner: 1 };
    *w = 5;
    return w.inner;
}

fn main() -> i32 {
    return 0;
}
