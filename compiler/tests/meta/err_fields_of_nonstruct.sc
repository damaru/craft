// expect: E607 line 5 col 26
use m = include("../../std/meta.sc");

fn main() -> i32 {
    const n = m.fields_of(i32).len;
    return 0;
}
