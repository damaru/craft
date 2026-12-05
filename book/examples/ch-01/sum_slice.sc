fn sum_slice(xs: []i32) -> i32 {
    var acc: i32 = 0;
    for x in xs {
        acc += x;
    }
    return acc;
}

fn main() -> i32 {
    const a: [4]i32 = [4]i32{10, 20, 30, 40};
    const s = a[1..3];
    return sum_slice(s);
}