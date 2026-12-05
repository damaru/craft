struct Point {
    x: i32,
    y: i32,
}

fn classify(p: Point) -> str {
    return match p {
        Point { x: 0, y: 0 } => { "origin" }
        Point { x, y } if x == y => { "diagonal" }
        Point { x: -10..=10, y: -10..=10 } => { "near" }
        default => { "far" }
    };
}

fn main() -> i32 {
    const label = classify(Point { x: 3, y: 3 });
    if label.len > 0 { return 0; }
    return 1;
}