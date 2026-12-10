// expect: E300 line 7 col 29
// q: Q84
// `m` is listed but the body never uses it, so the capture list does not
// name an outer place (capture.c check_list).
fn main() -> i32 {
    const m: i32 = 1;
    const f = (x: i32) use [m] -> i32 => x;
    return 0;
}
