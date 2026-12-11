// expect: E200 line 11 col 18
// An unknown method is E200 on the receiver's type.
struct Circle { r: f32 }

fn Circle.area(self: &Circle) -> f32 {
    return self.r;
}

fn f() -> f32 {
    const c: Circle = Circle{ r: 1.0 };
    return c.nope();
}
