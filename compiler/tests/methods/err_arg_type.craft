// expect: E300 line 11 col 15
// A wrong argument type is E300 at the argument.
struct Circle { r: f32 }

fn Circle.move_to(self: ^Circle, x: f32) -> void {
    self.r = x;
}

fn f() -> void {
    var c: Circle = Circle{ r: 1.0 };
    c.move_to(true);
}
