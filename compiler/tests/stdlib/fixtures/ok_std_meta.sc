// q: Q2 Q98
// Smoke fixture for the stdlib area (ISS-688): std/meta.sc is reached by
// its toolchain spelling, and its compile-time surface is expanded during
// safec build.
use m = include(std/meta.sc);

struct Point {
    pub x: i32,
    pub y: i32,
    pub z: i32,
}

comptime fn point_ok(T: type) -> bool {
    const fs = m.fields_of(T);
    return fs.len == 3 && fs[0].name == "x" && fs[2].name == "z";
}

m.static_assert(point_ok(Point), "fields_of(Point)");

fn main() -> i32 {
    return 0;
}
