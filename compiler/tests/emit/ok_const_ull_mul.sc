// q: Q65
// Regression for 64-bit file-scope const multiplication with c_ulonglong.
// exit: 10
const U: c_ulonglong = ((((42661 as c_ulonglong) * (65536 as c_ulonglong)
    + (65230 as c_ulonglong)) * (65536 as c_ulonglong)
    + (40341 as c_ulonglong)) * (65536 as c_ulonglong)
    + (4874 as c_ulonglong));

fn main() -> i32 {
    return (U & 255 as c_ulonglong) as i32;
}
