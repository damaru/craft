// mode: run
use m = include("../../std/meta.sc");

struct Secret {
    pub id: i32,
    key: i32,
}

comptime fn count(T: type) -> usize {
    return m.fields_of(T).len;
}

fn main() -> i32 {
    const n = count(Secret);
    return 0;
}
