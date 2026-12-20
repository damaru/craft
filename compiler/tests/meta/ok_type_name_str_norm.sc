// ISS-670 item 3: meta.type_name normalises all string views to "str".
use m = include("../../std/meta.sc");

comptime fn tn(e: expr) -> str(static) {
    return m.type_name(m.type_of(e));
}

fn check_param(s: str) -> i32 {
    const ss: str(static) = "static";
    const t1: str(static) = tn(s);
    const t2: str(static) = tn("hello");
    const t3: str(static) = tn(ss);
    if t1 == "str" && t2 == "str" && t3 == "str" {
        return 0;
    }
    1
}

fn main() -> i32 {
    return check_param("ok");
}
