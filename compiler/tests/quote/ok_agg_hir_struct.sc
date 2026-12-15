// dump: hir
// q: Q44 Q108
// The struct half of ok_agg_hir_array: a quoted struct literal materialises
// as a struct-literal expression with the field's type, not as a call.
struct P { x: i32, y: i32 }
comptime fn mk_p() -> token { return quote { P { x: 4 } }; }
fn main() -> i32 {
    const p: P = mk_p();
    return p.x + p.y;
}
