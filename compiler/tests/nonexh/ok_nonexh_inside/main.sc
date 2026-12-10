// q: Q173
use d = include("dep.sc");

fn main() -> i32 {
    const k: d.Kind = d.Kind.A;
    return d.in_unit(k);
}
