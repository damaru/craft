// q: Q140
// §7.5/Q140: a temporary owner borrowed by a comparison or an operator lives
// to the end of its enclosing statement (a condition or match scrutinee has
// its own scope before the block/arms), and the operands of `==` are
// evaluated left to right before any borrow, so `v == v` is accepted.
fn make() -> own(i32) { return box(1); }

struct S { x: i32 }

fn S.equals(a: ref(S), b: ref(S)) -> bool { return a.x == b.x; }

satisfy PartialEq(S) { const equals = S.equals; }

fn condition() -> i32 {
    var n: i32 = 0;
    if *make() == 1 { n = 1; }
    while *make() == 1 { break; }
    return n;
}

fn scrutinee() -> i32 {
    return match *make() {
        1 => 10,
        default => 20
    };
}

fn statement() -> i32 {
    const a: i32 = *make();
    const b: i32 = *make() + 1;
    const v: S = S { x: 1 };
    const same: bool = v == v;
    return a + b + (same as i32);
}

fn main() -> i32 { return 0; }
