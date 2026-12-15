// `&&` and `||` short-circuit in compile-time code.  Both operands used to be
// evaluated before the operator was applied, so the ordinary guard
// `n != 0 && 10 / n > 1` trapped with `E601: division by zero` when n was 0,
// where the language says the right operand is not evaluated.
use m = include("../../std/meta.sc");

comptime fn over(n: i32) -> bool {
    return 10 / n > 1;
}

comptime fn never(n: i32) -> bool {
    return false && (1 / n == 1);
}

comptime fn always(n: i32) -> bool {
    return true || (1 / n == 1);
}

comptime fn guard(n: i32) -> bool {
    return n != 0 && over(n);
}

comptime fn or_guard(n: i32) -> bool {
    return n == 0 || over(n);
}

const A: bool = guard(0);
const B: bool = guard(5);
const C: bool = or_guard(0);
const D: bool = or_guard(5);
// The right operand must still be evaluated (and must still decide the value)
// when the left one does not.
const E: bool = true && (3 > 2);
const F: bool = false || (3 > 2);
const G: bool = never(0);
const H: bool = always(0);

m.assert(!A, "n != 0 && ... is false when n is 0, without dividing");
m.assert(B, "the guard still runs when n is not 0");
m.assert(C, "n == 0 || ... is true when n is 0, without dividing");
m.assert(D, "the right side runs when the left is false");
m.assert(E, "true && true");
m.assert(F, "false || true");
m.assert(!G, "false && traps-nothing");
m.assert(H, "true || traps-nothing");

fn main() -> i32 {
    return 0;
}
