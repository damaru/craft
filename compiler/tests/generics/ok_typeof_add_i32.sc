// mode: run
// q: Q199
// `-> typeof(a + b)` over i32 operands: `typeof` of the addition resolves to
// the operator's result type and the body's `a + b` has that same type.
// The generic spelling is covered by ok_typeof_generic_add_i32.sc and
// ok_typeof_generic_add_f64.sc.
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
