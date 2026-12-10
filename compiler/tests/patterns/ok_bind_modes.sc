// q: Q124
struct Point { x: i32, y: i32 }

fn shared(p: Point) -> i32 {
    return match &p {
        Point { x, y } => *x + *y,
    };
}

fn exclusive(v: Point) -> i32 {
    var q = v;
    return match ^q {
        Point { x, y } => *x + *y,
    };
}
