// q: Q173
use d = include("dep.sc");

fn main() -> i32 {
    const k: d.Kind = d.Kind.A;
    match k {
        d.Kind.A => { return 1; }
        default => { return 0; }
    }
    return 0;
}
