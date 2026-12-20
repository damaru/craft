// mode: run
// exit: 60
// q: Q205
// Const type parameters as const arguments: explicit and inferred at struct
// literals and methods, and arithmetic in a type argument (`Box(N - 1)`)
// resolved per instantiation.  Two ranks (3 and 2) are materialized.
struct Box(const N: u64) {
    v: [N]i32,
}

fn Box(const N: u64).rank(self: ref(Box(N))) -> u64 {
    return N;
}

fn Box(const N: u64).first(self: ref(Box(N))) -> i32 {
    return self.v[0];
}

fn shrink(const N: usize, b: Box(N)) -> Box(N - 1) {
    return Box(N - 1) { v: [9, ..] };
}

fn main() -> i32 {
    var a: Box(3) = Box(3) { v: [7, 8, 9] };
    var b: Box(2) = shrink(3, a);
    var c: Box(2) = Box(2) { v: [4, 5] };
    const r: i32 = (a.rank() as i32) * 10 + (b.rank() as i32) * 5 + a.first() + b.first() + c.first();
    return r;
}
