// source: refs/zig/test/behavior/this.zig
// tags: portable zig
// c-note: @This() container modelling dropped; runtime parts kept: module add(1,2)==3 and Point addOne increments x,y (12,34 -> 13,35)
struct Point {
    x: i32,
    y: i32,
}
fn add(a: i32, b: i32) -> i32 {
    return a + b;
}
fn main() -> i32 {
    if (add(1, 2) != 3) { return 1; }
    var pt: Point = Point { x: 12, y: 34 };
    pt.x = pt.x + 1;
    pt.y = pt.y + 1;
    if (pt.x != 13) { return 1; }
    if (pt.y != 35) { return 1; }
    return 0;
}
