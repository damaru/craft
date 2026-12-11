// xfail: the imported macro body is not restored from the .sci interface (exports.c fill_ctfn skips `body`); the quote would resolve `make_int` and the private alias `Int` at the definition site, but the call is E601 "has no implementation"
// q: Q188
use d = include("dep.sc");

fn main() -> i32 {
    const y: i32 = d.make(9);
    return y;
}
