struct Point {
    x: i32,
    y: i32,
}

const LIMIT: i32 = 10;

fn add(a: i32, b: i32) -> i32 {
    return a + b * 2;
}

fn main() -> i32 {
    var s: i32 = 0;
    for i in 0..LIMIT {
        if i % 2 == 0 {
            s += add(i, 1);
        } else {
            s -= 1;
        }
    }
    while s > 100 {
        s = s - 1;
    }
    return s;
}
