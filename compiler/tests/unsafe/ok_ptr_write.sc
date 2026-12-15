// q: Q83 Q120
// A write through a raw pointer lands in the pointee, not in the binding that
// holds the pointer: `p` is an immutable parameter and stays one, so `*p = e`
// is not E003.  Writing through a raw pointer is an `unsafe` operation
// (language.md §12.3), and each case below is written inside `unsafe`.
struct S { x: i32 }

fn set(p: ptr(i32)) -> void {
    unsafe { *p = 5; }
}

fn add(p: ptr(i32)) -> void {
    unsafe { *p += 5; }
}

fn set_deep(p: ptr(ptr(i32))) -> void {
    unsafe { **p = 5; }
}

fn set_field(p: ptr(S)) -> void {
    unsafe { (*p).x = 5; }
}

// The same write reached through an exclusive borrow of the pointer: `q` is
// not the binding being written, the pointee is.
fn via_mut(q: mut(ptr(i32))) -> void {
    unsafe { **q = 5; }
}
