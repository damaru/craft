pub struct Circle {
    pub r: f64,
}

pub fn Circle.area(self: &Circle) -> f64 {
    return 3.141592653589793 * self.r * self.r;
}

pub fn Circle.scale(self: ^Circle, k: f64) -> void {
    self.r *= k;
}

fn main() -> i32 {
    var c = Circle { r: 2.0 };
    c.scale(3.0);
    const a = c.area();
    if a > 100.0 { return 0; }
    return 1;
}