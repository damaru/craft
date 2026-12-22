// q: Q93 Q140
// M4b ISS-674: a qualified requirement operation `R.op(...)` resolves through
// the requirements in the body's Env, and the result coerces to the declared
// return type.
fn eqv(T: type, a: T, b: T) -> bool where PartialEq(T) {
    return PartialEq.equals(&a, &b);
}

fn main() -> i32 {
    const r: bool = eqv(i32, 1, 1);
    if !r {
        return 1;
    }
    return 0;
}
