// mode: run
// q: Q77 Q81 Q122
// Two-phase receiver borrow (Q81): the `self: mut(V)` receiver of `v.push`
// is reserved when formed and checked as shared while the argument `v.len()`
// reads `v`; it activates only at the call, so `v.push(v.len())` is accepted.
struct V { n: usize }

fn V.len(self: ref(V)) -> usize { return self.n; }
fn V.push(self: mut(V), x: usize) { self.n += x; }

fn f() -> void {
    var v: V = V { n: 0 };
    v.push(v.len());
}

fn main() -> i32 {
    return 0;
}
