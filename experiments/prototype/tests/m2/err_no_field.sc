// expect: line 10
struct Point {
    x: i32,
    y: i32,
}
fn get(p: ref(Point)) -> i32 {
    return p.x;
}
fn bad(p: ref(Point)) -> i32 {
    return p.z;
}
fn main() -> void {
}
