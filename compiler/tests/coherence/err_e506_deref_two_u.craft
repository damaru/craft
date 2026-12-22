// expect: E506 line 12
// q: Q155
// Deref is determining on its first argument: one type may have only one
// dereference target, so a second U is an overlap.
struct W { x: i32 }

fn w_ref(self: ref(W)) -> ref(i32) {
    return &self.x;
}

satisfy Deref(W, i32) { const deref = w_ref; }
satisfy Deref(W, u8) { const deref = w_ref; }
