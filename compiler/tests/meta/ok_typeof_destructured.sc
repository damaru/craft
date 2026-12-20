// meta.type_of on destructured tuple and struct locals (ISS-670).
// mode: check
use m = include("../../std/meta.sc");

struct Pair {
    x: i32,
    y: bool,
}

comptime fn tn(e: expr) -> str(static) {
    return m.type_name(m.type_of(e));
}

fn main() -> i32 {
    const (a, b): (i32, bool) = (1, true);
    const Pair { x: px, y: py }: Pair = Pair { x: 2, y: false };
    const s1: str(static) = tn(a);
    const s2: str(static) = tn(b);
    const s3: str(static) = tn(px);
    const s4: str(static) = tn(py);
    if (s1 == "i32" && s2 == "bool" && s3 == "i32" && s4 == "bool") {
        return 0;
    }
    1
}
