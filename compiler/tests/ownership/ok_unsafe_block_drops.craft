// dump: drops
// q: Q86 Q41
// An unsafe block suspends unsafe-operation checks but still drops its owner
// locals at scope exit, in reverse declaration order.
fn f() -> i32 {
    unsafe {
        const p: own(i32) = box(1);
        const q: own(i32) = box(2);
        return *p + *q;
    }
}

fn main() -> i32 {
    return f();
}
