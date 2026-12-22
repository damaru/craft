// q: Q78
// Q78: swap, replace and take move values through mut borrows and leave the
// places Owned; no drop runs inside them.
fn f() -> i32 {
    var a: own(i32) = box(1);
    var b: own(i32) = box(2);
    swap(^a, ^b);
    const old: i32 = replace(^a, 3);
    var o: Option(own(i32)) = Option.Some(box(4));
    const t: Option(own(i32)) = take(^o);
    drop(t);
    return *a + *b + old;
}

fn main() -> i32 {
    return f();
}
