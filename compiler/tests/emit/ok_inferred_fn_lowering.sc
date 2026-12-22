// q: Q99 Q100
// Private functions with omitted/hole parameter and return types are
// monomorphised per call like declared generics after scheme generalisation.
fn identity(x) { return x; }
fn double(x) { return x + x; }
fn less(x, y) -> bool { return x < y; }
fn keep(x: _) -> _ { return x; }

fn main() -> i32 {
    const a = identity(21);
    const b: i64 = identity(21 as i64);
    const c = identity(true);
    const d = double(2);
    const e = double(1.5);
    const f = less(1, 2);
    const g = keep(9);
    if a != 21 { return 1; }
    if b != 21 as i64 { return 2; }
    if !c { return 3; }
    if d != 4 { return 4; }
    if e != 3.0 { return 5; }
    if !f { return 6; }
    if g != 9 { return 7; }
    return 0;
}
