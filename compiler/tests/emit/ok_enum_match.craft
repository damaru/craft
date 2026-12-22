// q: Q50
// Tagged unions and plain enums lowered to C.  A payload enum is a tag plus a
// union of the variant payload structs; `match` on an owned value copies the
// copyable payload it binds, and a plain enum keeps its integer meaning and
// is matched by a `switch` statement (the multi-arm form) and by `if`
// chains (the guarded form).
// run: 0 9 10 1 3
use io = cinclude("stdio.h");

enum Shape { Dot, Circle(i32), Rect(i32, i32) }
enum Color { Red, Green, Blue }

fn area(s: Shape) -> i32 {
    return match s {
        Shape.Dot => 0,
        Shape.Circle(r) => r * r,
        Shape.Rect(w, h) => w * h,
    };
}

fn pick(c: Color) -> i32 {
    if c == Color.Red {
        return 1;
    } else if c == Color.Green {
        return 2;
    } else {
        return 3;
    }
}

fn main() -> i32 {
    const d: i32 = area(Shape.Dot);
    const c: i32 = area(Shape.Circle(3));
    const r: i32 = area(Shape.Rect(2, 5));
    const p1: i32 = pick(Color.Red);
    const p3: i32 = pick(Color.Blue);
    unsafe {
        io.printf("%d %d %d %d %d\n", d, c, r, p1, p3);
    }
    return 0;
}
