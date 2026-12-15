// q: Q205
// M4b B22 / ISS-675 #4: a `const n: usize` parameter of a function is usable
// as an array length, and the call instantiates it with the constant argument.
fn at(T: type, const n: usize, v: [n]i32) -> i32 {
    return v[0];
}

fn len(T: type, const n: usize, v: [n]T) -> usize {
    return n;
}

fn main() -> i32 {
    var a: [3]i32 = [1, 2, 3];
    const x: i32 = at(i32, 3, a);
    const m: usize = len(i32, 3, a);
    return x;
}
