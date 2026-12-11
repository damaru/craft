struct Point { x: i32, y: i32 }
enum Shape { Dot, Circle(i32) }

fn area(s: Shape) -> i32 {
    return match s {
        Shape.Circle(r) => r * r,
        _ => 0,
    };
}

fn main() -> i32 {
    var p: Point = Point { x: 2, y: 5 };
    p.y = p.y + 3;
    var a: [3]i32 = [4, 6, 8];
    var t: (i32, i32) = (1, 2);
    return p.x + p.y + a[1] + t.0 + t.1 + area(Shape.Circle(3));
}
