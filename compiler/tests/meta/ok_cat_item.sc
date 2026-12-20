// mode: run
// Item position: a `comptime fn` whose declared result type is the refinement `decl`
// yields a token of the item category, and Item/Items fit each other (the
// compiler's rule, not equality).
//
// This fixture inspects the token only: expanding a `-> decl` macro *in* item
// position still reports `E605: quote body does not parse as item`, a
// different diagnosis from the statement-position gap fixed under ISS-147.
use m = include("../../std/meta.sc");

comptime fn an_item() -> decl {
    return quote {
        struct Added {
            pub x: i32,
        }
    };
}

comptime fn item_ok() -> bool {
    return m.category(an_item()) == m.Cat.Item &&
           m.fits(an_item(), m.Cat.Item) &&
           m.fits(an_item(), m.Cat.Items) &&
           !m.fits(an_item(), m.Cat.Expr) &&
           m.cat_name(m.category(an_item())) == "item";
}

m.static_assert(item_ok(), "a quote of one item");

fn main() -> i32 {
    return 0;
}
