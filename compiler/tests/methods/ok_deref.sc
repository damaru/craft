// q: Q155
// A user `Deref` satisfaction bridges the wrapper to its target, so the
// target's method is found after the single deref step.
struct Circle { r: f32 }

struct Wrapper { inner: Circle }

fn Circle.area(self: &Circle) -> f32 {
    return self.r * self.r;
}

fn wrapper_deref(self: ref(Wrapper)) -> ref(Circle) {
    return &self.inner;
}

satisfy Deref(Wrapper, Circle) { const deref = wrapper_deref; }

fn f(w: Wrapper) -> f32 {
    const x: Wrapper = w;
    return x.area();
}
