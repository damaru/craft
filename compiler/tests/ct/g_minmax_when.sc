// q: Q179
// Q179 in a `when` condition: the folded min/max values are constants the
// condition can be decided from, so both branches are taken.
when (u8.max_value() == 255) {
    const A: i32 = 1;
}
when (i8.min_value() == -128) {
    const B: i32 = 2;
}
const S: i32 = A + B;
fn main() -> i32 { return S; }
