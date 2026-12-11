// q: Q140
// expect: E505 line 5 col 14
struct Point { x: i32, y: i32 }
fn f(a: Point, b: Point) -> bool {
    return a == b;
}
