// q: Q98
include("geom.sc");
use g = include("geom.sc");

fn offset(p: Point) -> i32 {
    const q: g.Point = g.Point { x: g.ORIGIN, y: p.y };
    return q.x + ORIGIN + p.x;
}
