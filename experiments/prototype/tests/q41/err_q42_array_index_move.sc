// expect: E002
// Q42 (R6-03): an element of an array of own(T) is an owner place; moving out of a[i] is E002
struct Cell {
    v: i32,
}

fn eat(c: own(Cell)) -> void {
    free(c);
}

fn main() -> void {
    var a: [2]own(Cell) = [2]own(Cell){alloc_own(Cell), alloc_own(Cell)};
    eat(a[0]);
    eat(a[0]);
}
