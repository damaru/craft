// q: Q31 Q108
struct Point { x: i32, y: i32 }

fn tuple(t: (i32, i32)) -> i32 {
    const (a, b) = t;
    return a + b;
}

fn skip(t: (i32, i32)) -> i32 {
    const (a, _) = t;
    return a;
}

fn struct_pat(p: Point) -> i32 {
    const Point { x, y } = p;
    return x + y;
}

fn mut_tuple(t: (i32, i32)) -> i32 {
    var (a, b) = t;
    a = a + b;
    return a;
}
