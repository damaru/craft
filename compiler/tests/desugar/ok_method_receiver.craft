// dump: hir
// q: Q128
// A dot call becomes the qualified call `area(adj(c))`.
// A `&` receiver borrows shared (`borrow shared recv`); a `mut` receiver
// borrows exclusively (`borrow excl recv`).
struct Circle { r: f32 }

fn Circle.area(self: &Circle) -> f32 { return self.r; }
fn Circle.move_to(self: ^Circle, x: f32) -> void { self.r = x; }

fn f() -> f32 {
    var c: Circle = Circle { r: 2.0 };
    const a: f32 = c.area();
    var m: mut(Circle) = ^c;
    m.move_to(3.0);
    return a;
}
