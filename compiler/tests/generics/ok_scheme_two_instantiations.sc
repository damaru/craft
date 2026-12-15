// q: Q99
// M4b B25 / ISS-675 #5: one generalised private function instantiated at two
// different types; the second call gets fresh type variables of its own.
fn same(x, y) { return x == y; }
fn id(x) { return x; }

fn main() -> i32 {
    const a: bool = same(1, 2);
    const b: bool = same(true, false);
    const c: i32 = id(7);
    const d: bool = id(true);
    return 0;
}
