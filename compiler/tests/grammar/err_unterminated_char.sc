// xfail: ported prototype case; error cascade/position differs from the prototype
// expect: E100 line 3
fn main() -> i32 {
    const c: i32 = 'a;
    return 0;
}
