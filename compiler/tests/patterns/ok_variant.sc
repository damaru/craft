// q: Q50
enum Shape { Dot, Circle(i32), Rect(i32, i32) }

fn unit(s: Shape) -> i32 {
    return match s {
        Shape.Dot => 0,
        Shape.Circle(_) => 1,
        Shape.Rect(_, _) => 2,
    };
}

fn payload(s: Shape) -> i32 {
    return match s {
        Shape.Dot => 0,
        Shape.Circle(r) => r,
        Shape.Rect(w, h) => w + h,
    };
}
