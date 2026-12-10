// expect: E322 line 7 col 5
// q: Q173
include("dep.sc");

fn main() -> i32 {
    const k: Kind = Kind.A;
    match k {
        Kind.A => { }
        Kind.B => { }
    }
    return 0;
}
