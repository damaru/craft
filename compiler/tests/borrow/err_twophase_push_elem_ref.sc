// q: Q77 Q81 Q122
// A shared borrow of an element (`&v.a[0]`) passed as an argument is live at
// the call; the reserved exclusive receiver borrow of `v.push` activates
// there and overlaps it, so the call is E001 (Q81).  (A local test container
// with the element place exposed as a field gives the same shape as
// `v.push(&v[0])` without depending on the M4 std/vec stub.)
// expect: E001 line 14 col 11
struct V { a: [2]usize, n: usize }

fn V.push(self: mut(V), x: ref(usize)) { self.n += *x; }

fn f() -> void {
    var v: V = V { a: [1, 2], n: 0 };
    v.push(&v.a[0]);
}

fn main() -> i32 {
    return 0;
}
