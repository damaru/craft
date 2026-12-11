// q: Q128
// A mutating method on a `var` value: `self: ^Circle` takes `^c`.
struct Circle { x: f32, y: f32, r: f32 }

fn Circle.move_to(self: ^Circle, x: f32) -> void {
    self.x = x;
}

fn f() -> void {
    var c: Circle = Circle{ x: 0.0, y: 0.0, r: 1.0 };
    c.move_to(1.0);
}
