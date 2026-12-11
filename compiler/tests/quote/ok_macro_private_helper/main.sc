// xfail: the imported macro body is not restored from the .sci interface (exports.c fill_ctfn skips `body`), so the quote never runs and the private helper is not reached; the expansion is E601 "has no implementation"
// q: Q188
use d = include("dep.sc");

fn main() -> i32 {
    const y: i32 = d.thrice(14);
    return y;
}
