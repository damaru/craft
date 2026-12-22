// mode: run
// q: Q164
/* A function-local `const` is a compile-time name exactly as an item-level
   one is: `N` in `[N]T` is "a constant" in the term language (language.md
   §4.3).  Before ISS-167 the length resolver consulted only item-level
   constants, so `[N]i32` reported E511 at `N` and then typed the array as
   `usize`.  A chain through other local constants folds too. */
fn main() -> i32 {
    const N: usize = 16;
    var b: [N]i32 = [0, ..];
    const M: usize = N / 2 + 1;
    var c: [M]i32 = [0, ..];
    return b[0] + c[M - 1];
}
