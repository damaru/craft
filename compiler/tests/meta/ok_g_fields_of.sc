// xfail: std/meta.sc does not declare `fields_of`; its result type `[]Field` cannot be written while the front end rejects the needed declarations (a refinement parameter and `str(static)`), so `m.fields_of` is E200
use m = include("../../std/meta.sc");

struct Point {
    pub x: i32,
    pub y: i32,
}

fn main() -> i32 {
    const n = m.fields_of(Point).len;
    return 0;
}
