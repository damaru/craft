// ISS-659: Token-tree macro call sugar `name!(...)`, `name!{...}`, `name![...]`
// desugaring to `name(quote { ... })` with standard `$` splice semantics.
// mode: run
// exit: 0

use m = include("../../std/meta.sc");

comptime fn jsx(t: token) -> str(static) {
    return m.text_of(t);
}

fn main() -> i32 {
    const a: str(static) = jsx!(<h1> this is a heading </h1>);
    const b: str(static) = jsx!{ <div class="card">hi</div> };
    const c: str(static) = jsx![ <p>ok</p> ];
    if a != "<h1> this is a heading </h1>" { return 1; }
    if b != "<div class=\"card\">hi</div>" { return 2; }
    if c != "<p>ok</p>" { return 3; }
    0
}
