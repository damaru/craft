// q: Q128
// An inherent method called in dot form; `self: &Circle` borrows the
// receiver, which is a `const` place.
struct Circle { x: f32, y: f32, r: f32 }

fn Circle.area(self: &Circle) -> f32 {
    const PI: f32 = 3.14;
    return self.r * self.r * PI;
}

fn f() -> f32 {
    const c: Circle = Circle{ x: 0.0, y: 0.0, r: 2.0 };
    return c.area();
}

// A by-value `self: Circle` receiver on a parameter: the `.` builder must not
// pre-report a missing member, since only the checker knows this is a method.
fn Circle.scaled(self: Circle, k: f32) -> f32 {
    return self.r * k;
}

fn use_param(c: Circle) -> f32 {
    return c.scaled(2.0);
}
