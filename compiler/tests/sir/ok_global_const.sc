// dump: sir
// q: Q143
// A top-level `const` is a `PB_GLOBAL` place in the body's globals table and
// a shared borrow of it forms a loan on the const place (static lifetime).
const C: i32 = 2;
const D: i32 = 5;

fn read() -> i32 {
    return C + D;
}

fn borrow() -> i32 {
    const r: ref(i32) = &C;
    return *r + D;
}

fn main() -> i32 {
    return read() + borrow();
}
