// mode: run
// exit: 9
// ISS-661 (secondary): `var xs: [4]u32 = [1,2,3,4]; xs[2] = 9;` in
// compile-time code failed E511 ("assignment to a non compile-time place")
// although the binding and the read were already compile-time values.  The
// interpreter now stores through the element path into a copy of the root
// value and rebinds it: xs[2] reads back 9.
comptime fn f() -> i32 {
    var xs: [4]i32 = [1, 2, 3, 4];
    xs[2] = 9;
    return xs[2];
}

const N: i32 = f();

fn main() -> i32 { return N; }
