// q: Q50 Q124
enum Shape { Dot, Circle(i32), Rect(i32, i32) }

fn shared(s: Shape) -> i32 {
    return match &s {
        Shape.Dot => 0,
        Shape.Circle(r) => *r,
        Shape.Rect(w, h) => *w + *h,
    };
}

fn exclusive(s: Shape) -> i32 {
    var v = s;
    return match ^v {
        Shape.Dot => 0,
        Shape.Circle(r) => {
            *r = *r + 1;
            *r
        }
        Shape.Rect(w, h) => *w + *h,
    };
}
