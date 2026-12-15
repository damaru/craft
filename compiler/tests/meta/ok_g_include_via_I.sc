// q: Q2
// flags: -I compiler/std -I std
// The registry key of an intrinsic is derived from the callee unit's real
// path, not from the search root it was found through, so a std unit reached
// as `-I <std-dir>` + include("meta.sc") must dispatch exactly like the same
// unit reached as `../../std/meta.sc` (ok_g_include_via_rel.sc has the same
// text; only the include differs).  Before that, intrinsic lookup matched the
// name across fixed unit keys, which happened to work here but left the key
// itself underived.
use m = include("meta.sc");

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
