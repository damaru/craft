// mode: run
// An identifier reports Cat.Ident and fits *every* category.  This is the trap
// the split between category and fits exists to prevent: a macro that writes
// `category(e) == Cat.Expr` rejects `helper`, while `fits(e, Cat.Expr)` accepts
// it, exactly as the compiler does when it splices an identifier.
use m = include("../../std/meta.sc");

fn helper(a: i32) -> i32 {
    return a;
}

struct Point {
    pub x: i32,
}

comptime fn ident_ok(e: token) -> bool {
    return m.category(e) == m.Cat.Ident &&
           m.category(e) != m.Cat.Expr &&
           m.fits(e, m.Cat.Expr) &&
           m.fits(e, m.Cat.Type) &&
           m.fits(e, m.Cat.Stmt) &&
           m.fits(e, m.Cat.Item) &&
           m.cat_name(m.category(e)) == "identifier";
}

m.static_assert(ident_ok(helper), "a function name is an identifier");
m.static_assert(ident_ok(Point), "a type name is an identifier");

fn main() -> i32 {
    return 0;
}
