// mode: run
// q: Q122
// The route §11.4 names for direct mutation of GC-managed data: `unsafe`.
// A `mut(gc(T))` is an exclusive borrow of the *handle*, not of the pointee,
// so writing the handle through it is ordinary safe code; writing the
// pointee through the handle is still the unsafe operation.  ISS-191.
fn in_unsafe(g: gc(i32)) -> void {
    unsafe { *g = 1; }
}

struct S { x: i32 }

fn field_in_unsafe(g: gc(S)) -> void {
    unsafe { g.x = 1; }
}

fn index_in_unsafe(g: gc([4]i32)) -> void {
    unsafe { g[0] = 1; }
}

fn rebind_handle(g: gc(i32), h: mut(gc(i32))) -> void {
    *h = g;
}

fn main() -> i32 {
    return 0;
}
