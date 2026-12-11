// xfail: std/meta.sc does not declare `fields_of`, so the in-unit visibility rule (all fields, private ones included) cannot be observed; `m.fields_of` is E200
use m = include("../../std/meta.sc");

struct Secret {
    pub id: i32,
    key: i32,
}

fn @count(T: type) -> usize {
    return m.fields_of(T).len;
}

fn main() -> i32 {
    const n = count(Secret);
    return 0;
}
