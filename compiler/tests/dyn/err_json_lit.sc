// M10: json.lit rejects malformed JSON at compile time with E601 (Q141).
// expect: E601 line 410 file json.sc
// q: Q141
use json = include("../../std/json.sc");

const BAD: str(static) = json.lit(r#"{"a": [1, 2,]}"#);

fn main() -> i32 { 0 }
