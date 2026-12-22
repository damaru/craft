// mode: run
// exit: 3
// q: Q42
// Q42: moving the whole array of owners is allowed; only a part move out of
// an element is rejected.
fn f() -> i32 {
    const a: [2]own(i32) = [box(1), box(2)];
    const b: [2]own(i32) = a;
    return *b[0] + *b[1];
}

fn main() -> i32 {
    return f();
}
