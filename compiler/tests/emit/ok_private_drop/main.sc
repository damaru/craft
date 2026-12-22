// q: Q75
// A satisfaction-bound function declared private in an imported unit is
// emitted with external linkage, so the importer's generated drop glue links.
use app = include("app.sc");

fn main() -> i32 {
    const x = app.make();
    return x.n - 1;
}
