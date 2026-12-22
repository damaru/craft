// dump: hir
// q: Q44 Q108
// A `comptime fn` that returns a quoted array literal materialises as an array
// literal EXPRESSION in the caller, each element ground-typed, never as a
// call to the macro.  This golden pins that shape (ISS-144 item 2).
comptime fn mk_arr() -> token { return quote { [1, 2] }; }
fn main() -> i32 {
    const a: [2]i32 = mk_arr();
    return a[0] + a[1];
}
