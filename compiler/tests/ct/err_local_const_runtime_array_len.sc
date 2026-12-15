// expect: E511 line 9
// ISS-213: a function-local `const` whose initialiser has no compile-time
// value (ISS-167 registers it for array lengths) reports E511 once, at the
// culprit `x`.  The reference to `N` in `[N]i32` must not add a second E511
// naming `N`, and because the length is error-typed the `[0, ..]` literal and
// the `b[0]` index must not add E300 or E505 cascades.  The E511 position is
// the `x` inside N's initialiser, not the `N` in the type.
fn main(x: i32) -> i32 {
    const N: usize = x as usize;
    var b: [N]i32 = [0, ..];
    return b[0];
}
