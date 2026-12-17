// dump: sir
// q: Q137
// In a generic body an abstract `T` is assumed to need a drop unless a
// `Copy(T)` bound makes it Copy; a generic owner field also drops its `T`.
struct Box(T: type) { v: T }

fn unwrap_box(T: type, b: Box(T)) -> T {
    const Box { v } = b;
    return v;
}

fn consume(T: type, x: T) -> void {
}

fn copy_bound(T: type, x: T) -> T where Copy(T) {
    const y: T = x;
    return y;
}

fn main() -> i32 {
    return 0;
}
