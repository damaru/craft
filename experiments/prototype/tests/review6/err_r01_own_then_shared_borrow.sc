// expect: error[E002]
struct Cell {
    v: i32,
}

fn eat(c: own(Cell)) -> void {
    free(c);
}

fn mk() -> own(Cell) {
    return alloc_own(Cell);
}

fn look2(a: ref(Cell), b: ref(Cell)) -> i32 {
    return a.v + b.v;
}

fn rown(r: ref(Cell), o: own(Cell)) -> i32 {
    const v: i32 = r.v;
    eat(o);
    return v;
}

fn mown(r: mut(Cell), o: own(Cell)) -> i32 {
    eat(o);
    r.v = 1;
    return 0;
}

fn mref(r: mut(Cell), s: ref(Cell)) -> i32 {
    r.v = s.v;
    return 0;
}

fn ownref(o: own(Cell), r: ref(Cell)) -> i32 {
    eat(o);
    return r.v;
}

fn main() -> void {
    var c: own(Cell) = mk();
    const r: i32 = ownref(c, &c);
}
