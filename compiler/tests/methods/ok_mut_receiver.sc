// q: Q128
// The receiver has type `mut(T)` and a `self: mut(T)` method reborrows it.
struct Circle { x: f32, y: f32, r: f32 }

fn Circle.move_to(self: ^Circle, x: f32) -> void {
    self.x = x;
}

fn f() -> void {
    var c: Circle = Circle{ x: 0.0, y: 0.0, r: 1.0 };
    var m: mut(Circle) = ^c;
    m.move_to(2.0);
}
