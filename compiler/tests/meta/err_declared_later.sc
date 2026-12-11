// expect: E607 line 6 col 16
// xfail: std/meta.sc does not declare `fields_of`, so the call is E200 for the missing member and never reaches the E607 "not yet declared at the call" check
use m = include("../../std/meta.sc");

fn main() -> i32 {
    const n = m.fields_of(Later).len;
    return 0;
}

struct Later {
    pub x: i32,
}
