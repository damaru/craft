// expect: E400 line 12
// expect: E400 line 18
// expect: E400 line 22
// q: Q122
// §11.4: a gc(T) handle is `Copy` and handles alias at run time, so safe code
// may form only shared borrows of it; checked mutation of GC-managed data goes
// through a cell, and the only direct route is `unsafe`.  Outside `unsafe` a
// write to the pointee is an unsafe operation (§12.4), and the binding's
// mutability does not change that: the handle is shared, not owned.  The same
// rule covers every write path -- deref, field and index.  ISS-191.
fn gc_write(g: gc(i32)) -> void {
    *g = 1;
}

struct S { x: i32 }

fn gc_field(g: gc(S)) -> void {
    g.x = 1;
}

fn gc_index(g: gc([4]i32)) -> void {
    g[0] = 1;
}

fn main() -> i32 {
    return 0;
}
