// expect: E003 line 12 col 5
// A `self: mut(T)` method called through a shared borrow is E003.
struct Circle { r: f32 }

fn Circle.move_to(self: ^Circle, x: f32) -> void {
    self.r = x;
}

fn f() -> void {
    const c: Circle = Circle{ r: 1.0 };
    const r: ref(Circle) = &c;
    r.move_to(2.0);
}
