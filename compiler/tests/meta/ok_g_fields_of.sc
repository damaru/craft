// fields_of: declaration order, field count and first/last names, and the
// run-time `.len` of the returned slice (a constant from ct_materialise).
use m = include("../../std/meta.sc");

struct Point {
    pub x: i32,
    pub y: i32,
    pub z: i32,
}

comptime fn fields_ok(T: type) -> bool {
    const fs = m.fields_of(T);
    return fs.len == 3 && fs[0].name == "x" && fs[2].name == "z";
}

m.static_assert(fields_ok(Point), "fields_of(Point)");

fn main() -> i32 {
    var n: usize = m.fields_of(Point).len;
    if n != 3 {
        return 1;
    }
    return 0;
}
