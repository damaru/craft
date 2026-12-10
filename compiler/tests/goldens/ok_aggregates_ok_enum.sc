// dump: hir
// q: Q50
enum Shape { Dot, Circle(i32), Rect(i32, i32) }

fn dot() -> Shape { return Shape.Dot; }
fn circle() -> Shape { return Shape.Circle(1); }
fn rect() -> Shape { return Shape.Rect(2, 3); }
fn as_shape() -> Shape { return Shape.Circle(4); }
