// ISS-666 item 2: calling an imported comptime fn whose body uses a defining-unit import alias.
use dep = include("dep.sc");

fn main() -> i32 {
    const s: str(static) = dep.tname(42);
    if s == "i32" { return 0; }
    1
}
