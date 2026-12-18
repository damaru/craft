// q: Q42 Q41
// Port of prototype q41/err_q42_array_copy_use.sc: an array of own(T) moves
// as a whole, and the moved-from array cannot be used (E002).
// expect: E002 line 10 col 19
struct Cell { v: i32 }

fn main() -> i32 {
    var a: [1]own(Cell) = [box(Cell { v: 0 })];
    const b: [1]own(Cell) = a;
    return a[0].v + b[0].v;
}
