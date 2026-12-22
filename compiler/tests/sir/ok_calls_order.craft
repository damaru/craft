// dump: sir
// q: Q81
// Calls evaluate the callee, the receiver and then the arguments left to
// right; each operand is complete before the next starts (language §7.5).
// A mutating method's receiver borrow is reserved before the argument and
// activated at the call terminator.
struct S { x: i32 }

fn S.bump(self: ^S, d: i32) -> void {
    self.x = self.x + d;
}

fn add(a: i32, b: i32) -> i32 {
    return a + b;
}

fn side(x: i32) -> i32 {
    return x;
}

fn chain(x: i32) -> i32 {
    return side(x) + side(x + 1);
}

fn main() -> i32 {
    var s: S = S { x: 1 };
    s.bump(side(2));
    const a: i32 = add(side(3), side(4));
    return chain(a) + s.x;
}
