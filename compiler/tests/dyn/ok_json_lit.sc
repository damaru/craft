// M10: json.lit compile-time JSON validator accepts valid RFC 8259 JSON (Q141).
// q: Q141 Q177 Q196
use json = include("../../std/json.sc");

const J1: str(static) = json.lit(r#"{"a": [1, 2, true, false, null], "b": -3.14e+2}"#);
const J2: str(static) = json.lit(r#"[1, "hello\nworld", {}]"#);

fn main() -> i32 {
    if J1.len > 0 && J2.len > 0 { return 0; }
    1
}
