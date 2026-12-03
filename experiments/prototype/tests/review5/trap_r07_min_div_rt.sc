// trap: MIN / -1
// R5-07 (spec 7.1, 14.2): MIN / -1 at run time traps
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    var m: i32 = -2147483648;
    var d: i32 = -1 - (argc - 1);
    m = m / d;
    return m;
}
