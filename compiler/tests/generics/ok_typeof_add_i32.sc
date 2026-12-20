// mode: run
// q: Q199
// `-> typeof(a + b)` over i32 operands: `typeof` of the addition resolves to
// the operator's result type and the body's `a + b` has that same type.
// Deviation: the plan's generic spelling `fn add(T: type, a: T, b: T) ->
// typeof(a + b) where Add(T)` does not elaborate today (see
// err_typeof_generic_add_i32.sc / err_typeof_generic_add_f64.sc), so the
// concrete i32 form carries the ok check.
fn add(a: i32, b: i32) -> typeof(a + b) {
    return a + b;
}

fn main() -> i32 {
    var x: i32 = 2;
    var y: i32 = 3;
    var r: i32 = add(x, y);
    if r != 5 {
        return 1;
    }
    return 0;
}
