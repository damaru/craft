// exit: 0
// spec 8.4: a pattern may be a negative literal; INT64_MIN must lower to a valid constant.
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    var v: i64 = -9223372036854775807 - 1;
    match v {
        -9223372036854775808 => {
            return 0;
        }
        default => {
            return 1;
        }
    }
}
