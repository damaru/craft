// Item position: a `fn @` whose declared result type is the refinement `decl`
// yields a token of the item category, and Item/Items fit each other (the
// compiler's rule, not equality).
//
// The token is only inspected: expanding a `-> decl` macro *in* item position
// is a separate, older limitation (E605 on its own quote body, the same on
// master), so the expansion side of item position is not what this fixture
// pins down.
use m = include("../../std/meta.sc");

fn @an_item() -> decl {
    return quote {
        struct Added {
            pub x: i32,
        }
    };
}

fn @item_ok() -> bool {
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
