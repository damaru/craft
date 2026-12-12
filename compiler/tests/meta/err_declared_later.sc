// expect: E607 line 7 col 26
// Source order (§5.2): a structure query sees the unit as it stands at the
// call, so a type declared below the call is not yet visible and is E607.
use m = include("../../std/meta.sc");

fn main() -> i32 {
    const n = m.fields_of(Later).len;
    return 0;
}

struct Later {
    pub x: i32,
}
