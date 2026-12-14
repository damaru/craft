// q: Q199
/* language.md §4.3, the `typeof` bullet: an array length is an expression
   context, and the spelling for an extent is the named constant
   `const N: usize = sizeof(typeof(x));` then `[N]T`.  ISS-167: the local
   constant must fold when the length names it, and `sizeof(typeof(x))` must
   use the type Step 4 resolved for the operand. */
fn f(x: i32) -> usize {
    const N: usize = sizeof(typeof(x));
    var b: [N]u8 = [0, ..];
    return b.len;
}

fn main() -> i32 {
    return f(0) as i32;
}
