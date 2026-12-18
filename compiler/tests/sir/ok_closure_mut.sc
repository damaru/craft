// dump: sir
// q: Q84 Q123
// An exclusive capture with a written capture list makes a `mut` stack
// closure; the REF is a Mut loan and the upvar is a `mut(_, T)` local.
fn main() -> i32 {
    var n: i32 = 0;
    const f: mut((i32) -> i32) = (x: i32) use [^n] -> i32 => { n = x; n };
    return f(3);
}
