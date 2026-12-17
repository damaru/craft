// q: Q173
// warn: lint:unreachable_code line 11
include("dep.sc");

fn main() -> i32 {
    const k: Kind = Kind.A;
    match k {
        Kind.A => { return 1; }
        _ => { return 0; }
    }
    return 0;
}
