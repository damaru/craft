// q: Q83 Q120
// The accept side of E400 for a read: a value read through a raw pointer inside
// `unsafe`, of a plain and of a `const` pointee, a read of a value written
// through the same pointer, and the read reached through an exclusive borrow of
// the pointer.  Each `unsafe` block is the statement form the emitter lowers,
// with the `return` inside the braces.
fn get(p: ptr(i32)) -> i32 {
    unsafe { return *p; }
}
fn get_mut(p: ptr(i32)) -> i32 {
    unsafe {
        *p = *p + 1;
        return *p;
    }
}
fn get_const(p: ptr(const(i32))) -> i32 {
    unsafe { return *p; }
}
fn via_mut(q: mut(ptr(i32))) -> i32 {
    unsafe { return **q; }
}
