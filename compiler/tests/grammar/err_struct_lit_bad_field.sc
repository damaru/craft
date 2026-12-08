// xfail: ported prototype case; error cascade/position differs from the prototype
// expect: E114 line 3
fn main() -> i32 {
    const m = Map(K, V) { 1: 2 };
    return 0;
}
