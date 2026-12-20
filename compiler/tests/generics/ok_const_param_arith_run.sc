// mode: run
// exit: 23
// q: Q205
// Integer arithmetic over const parameters in type arguments and array
// lengths: N - 1, N + 1, N * 2, and same normal form across two expressions.
struct Box(const N: u64) {
    v: [N]i32,
}

fn head(const N: usize, v: [N - 1]i32) -> i32 {
    return v[0] + (N as i32);
}

fn main() -> i32 {
    var a: [2]i32 = [10, 20];
    var b: Box(4) = Box(4) { v: [1, 2, 3, 4] };
    const x: [2 + 1]i32 = [1, 2, 3];
    const y: [3]i32 = x;
    const z: Box(2 * 2) = b;
    return head(3, a) + y[2] + (z.v[3] as i32) + y[0] + 2;
}
