// trap: shift count out of range
// R6-05 (spec 7.1, Q35): a negative run-time shift count traps.
fn sh(x: u8, n: i32) -> u8 {
    return x >> n;
}

fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    return sh(200, argc - 2) as i32;
}
