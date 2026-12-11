// q: Q128
// The qualified spelling `Circle.area(&c)` is the same call with the
// receiver written out.
struct Circle { x: f32, y: f32, r: f32 }

fn Circle.area(self: &Circle) -> f32 {
    return self.r * self.r;
}

fn f() -> f32 {
    const c: Circle = Circle{ x: 0.0, y: 0.0, r: 2.0 };
    return Circle.area(&c);
}
