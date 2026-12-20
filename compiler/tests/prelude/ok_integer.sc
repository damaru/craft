// mode: run
// exit: 6
// q: Q179
// Integer(T) holds for the integer types of language §13.2: i32, the c_*
// types and usize satisfy it (generics.md §4, Q179).
fn same(T: type, x: T) -> T where Integer(T) {
    return x;
}

fn main() -> i32 {
    const a: i32 = 1;
    const b: c_int = 2;
    const c: usize = 3;
    const x: i32 = same(i32, a);
    const y: c_int = same(c_int, b);
    const z: usize = same(usize, c);
    return x + (y as i32) + (z as i32);
}
