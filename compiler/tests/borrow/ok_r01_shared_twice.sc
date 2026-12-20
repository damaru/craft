// mode: run
// exit: 2
// q: Q37 Q41 Q124
// Port of prototype review6/ok_r01_shared_twice.sc: two shared borrows of
// the same owner in one call are accepted, and the owner is freed after.
struct Cell { v: i32 }

fn look2(a: ref(Cell), b: ref(Cell)) -> i32 {
    return a.v + b.v;
}
fn eat(c: own(Cell)) -> void { free(c); }
fn mk() -> own(Cell) { return box(Cell { v: 1 }); }

fn main() -> i32 {
    var c: own(Cell) = mk();
    const r: i32 = look2(&c, &c);
    eat(c);
    return r;
}
