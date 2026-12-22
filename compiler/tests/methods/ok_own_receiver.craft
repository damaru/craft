// q: Q128
// A `self: own(T)` method consumes the allocation.
struct Circle { x: f32, y: f32, r: f32 }

fn Circle.consume(self: own(Circle)) -> f32 {
    return self.r;
}

fn f() -> f32 {
    const c: Circle = Circle{ x: 0.0, y: 0.0, r: 4.0 };
    const o: own(Circle) = box(c);
    return o.consume();
}
