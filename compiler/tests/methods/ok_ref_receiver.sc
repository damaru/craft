// q: Q128
// The receiver already has type `ref(T)`, so a `self: ref(T)` method passes
// it through unchanged.
struct Circle { x: f32, y: f32, r: f32 }

fn Circle.area(self: &Circle) -> f32 {
    return self.r * self.r;
}

fn f() -> f32 {
    var c: Circle = Circle{ x: 0.0, y: 0.0, r: 3.0 };
    const r: ref(Circle) = &c;
    return r.area();
}
