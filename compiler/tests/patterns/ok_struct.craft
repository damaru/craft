// q: Q29 Q31
struct Point { x: i32, y: i32 }
struct Empty { }

fn named(p: Point) -> i32 {
    return match p {
        Point { x: 1, y } => y,
        Point { x, y: _ } => x,
    };
}

fn shorthand(p: Point) -> i32 {
    return match p {
        Point { x, y } => x + y,
    };
}

fn rest(p: Point) -> i32 {
    return match p {
        Point { x, .. } => x,
    };
}

fn only_rest(p: Point) -> i32 {
    return match p {
        Point { .. } => 0,
    };
}

fn empty(e: Empty) -> i32 {
    return match e {
        Empty {} => 0,
    };
}
