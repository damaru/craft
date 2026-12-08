// xfail: ported prototype case; error cascade/position differs from the prototype
// expect: E114 line 4
pragma(dynamic);
fn main() -> i32 {
    const m = map{ "a" 1 };
    return 0;
}
