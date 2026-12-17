// dump: sir
// q: Q108
// Aggregate literals and projections: struct, tuple, array, and an enum
// variant construction.
struct Point {
    x: i32,
    y: i32,
}

fn aggregates(a: i32, b: i32) -> i32 {
    const p = Point { x: a, y: b };
    const t = (a, b);
    const arr = [1, 2, 3];
    const pair = (p.x, t.1);
    const res: Result(i32, u8) = Result.Ok(arr[0]);
    const _ = res;
    return p.x + t.1 + arr[2] + pair.0;
}
