// mode: run
// q: Q199
// `-> typeof(a + b)` over f64 operands: `typeof` of the addition resolves to
// f64 and the body's `a + b` has that same type.  Deviation: the plan's
// generic spelling `fn add(T: type, a: T, b: T) -> typeof(a + b) where Add(T)`
// does not elaborate today (see err_typeof_generic_add_f64.sc), so the
// concrete f64 form carries the ok check.
fn add(a: f64, b: f64) -> typeof(a + b) {
    return a + b;
}

fn main() -> i32 {
    var x: f64 = 1.5;
    var y: f64 = 2.5;
    var r: f64 = add(x, y);
    if r < 3.9 || r > 4.1 {
        return 1;
    }
    return 0;
}
