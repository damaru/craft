// q: Q42
// Q42: moving an owner out of an indexed place is E002.
// expect: E002 line 6
fn f() -> i32 {
    var arr: [2]own(i32) = [box(1), box(2)];
    const x: own(i32) = arr[0];
    return *x;
}

fn main() -> i32 {
    return f();
}
