// xfail: an imported `fn @` body is not restored from the .sci interface (exports.c fill_ctfn skips the `body` record), so every imported macro call is E601 "has no implementation"; the import must rebuild the definition-site body and scope
// q: Q188
use d = include("dep.sc");

fn main() -> i32 {
    const y: i32 = d.twice(21);
    return y;
}
