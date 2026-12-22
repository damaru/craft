fn sum_range(xs: []i32) -> i32 {
    var acc: i32 = 0;
    for x in xs {
        acc += x;
    }
    return acc;
}

fn main() -> i32 {
    const data: [6]i32 = [1, 2, 3, 4, 5, 6];
    var total: i32 = 0;
    scope timeout(5s) {
        const a = start sum_range(data[0..3]);
        const b = start sum_range(data[3..6]);
        total = (a.join() or 0) + (b.join() or 0);
    }
    return total;
}