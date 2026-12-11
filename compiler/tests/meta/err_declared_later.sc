// expect: E607 line 6 col 16
// xfail: a call inside a function body is checked after every item is built, so `Later` is already declared when `fields_of` runs and no E607 is produced; source-order resolution at the call site is not implemented
use m = include("../../std/meta.sc");

fn main() -> i32 {
    const n = m.fields_of(Later).len;
    return 0;
}

struct Later {
    pub x: i32,
}
