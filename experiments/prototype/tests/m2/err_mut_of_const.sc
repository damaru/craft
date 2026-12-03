// expect: line 9
struct Cell {
    v: i32,
}
fn bump(c: mut(i32)) -> void {
}
fn main() -> void {
    const k: i32 = 1;
    bump(^k);
}
