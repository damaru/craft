// dump: sir
// q: Q80 Q81
// Compound assignment evaluates its place once and computes the read-modify-
// write; no old value is dropped before it is read.
fn ints() -> i32 {
    var x: i32 = 10;
    x += 5;
    x -= 3;
    x *= 2;
    x /= 4;
    x %= 3;
    return x;
}

fn array_el() -> i32 {
    var a: [3]i32 = [1, 2, ..];
    var i: i32 = 1;
    var j: i32 = 0;
    a[i] *= 3;
    a[j] += a[i];
    return a[i];
}

fn main() -> i32 {
    return ints() + array_el();
}
