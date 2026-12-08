// xfail: ported prototype case; parser gap recorded for the M1c fix batch
// expect: E114 line 4
pragma(dynamic);
fn main() -> i32 {
    const m = map{ "a" 1 };
    return 0;
}
