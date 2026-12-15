// q: Q2
// The reference side of the -I pair: std/meta reached as a path relative to
// this file, exactly as the other meta fixtures do it.  The twin fixture
// ok_g_include_via_I.sc has the same text (only the include differs) and
// reaches the unit through a search root instead.
use m = include("../../std/meta.sc");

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
    var n: usize = m.fields_of(Point).len;
    if n != 3 {
        return 1;
    }
    return 0;
}
