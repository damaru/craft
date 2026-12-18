// q: Q77 Q81 Q122
// The reserved exclusive receiver borrow of `v.push` conflicts with the
// exclusive borrow formed by `v.pop()` in the argument list: at the call the
// two exclusive loans overlap and activation is E001 (Q81).
// expect: E001 line 16 col 17
struct V { n: usize }

fn V.push(self: mut(V), x: usize) { self.n += x; }
fn V.pop(self: mut(V)) -> usize {
    self.n -= 1;
    return self.n;
}

fn f() -> void {
    var v: V = V { n: 1 };
    v.push(v.pop());
}

fn main() -> i32 {
    return 0;
}
