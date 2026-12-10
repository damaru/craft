// q: Q173
include("dep.sc");

fn main() -> i32 {
    const k: Kind = Kind.A;
    match k {
        Kind.A => { return 1; }
        _ => { return 0; }
    }
    return 0;
}
