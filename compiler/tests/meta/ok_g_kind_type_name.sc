// mode: run
use m = include("../../std/meta.sc");

fn main() -> i32 {
    const k = m.kind_of(i32);
    const s = m.type_name(i32);
    return 0;
}
