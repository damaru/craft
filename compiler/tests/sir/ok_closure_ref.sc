// dump: sir
// q: Q84 Q123
// A shared capture with a written capture list makes a `ref` stack closure;
// each borrow capture lowers to one shared REF temp, and the closure takes
// the temp by copy into its upvar local.
fn main() -> i32 {
    var n: i32 = 5;
    const f: ref((i32) -> i32) = (x: i32) use [&n] -> i32 => x + n;
    return f(1);
}
