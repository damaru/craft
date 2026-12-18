// ok_expr_macro.sc -- a compile-time function that returns an expression; a
// constant argument is spliced (port of ok_macro.sc, M2e e31).
//
// The parameter and result are `token`, not `expr`: the refinement names of
// spec/lib/meta.md 5.8 (`expr`, `stmt`, ...) are not declared types yet, so
// writing `expr` is E200. A token result in expression position parses as an
// expression, which is what this case needs.
//
// run: 42
// q: Q48 Q110 Q113

unsafe fn print_i32(x: i32) -> void;

comptime fn twice(x: token) -> token {
    return quote { $x + $x };
}

fn main() -> void {
    const v: i32 = twice(21);
    unsafe { print_i32(v); }
}
