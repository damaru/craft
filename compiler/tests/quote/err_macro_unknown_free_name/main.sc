// expect: E200 line 2 file dep.sc
// xfail: the imported macro body is not restored from the .sci interface (exports.c fill_ctfn skips `body`), so the call is E601 "has no implementation" instead of expanding the quote and reporting the undeclared free name `nope`
// q: Q188
use d = include("dep.sc");

fn main() -> i32 {
    return d.bad(1);
}
