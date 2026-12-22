// expect: E302 line 6 col 5
// q: Q121
// A missing unit variant is named in E302: "missing Shape.Tri".
enum Shape { Circle, Rect, Tri }
fn f(s: Shape) -> i32 {
    match s {
        Shape.Circle => { return 1; }
        Shape.Rect => { return 2; }
    };
    return 0;
}
