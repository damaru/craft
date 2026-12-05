fn add(a, b) {
    return a + b;
}

fn clamp(var x: i32, lo: i32, hi: i32) -> i32 {
    if x < lo { x = lo; }
    if x > hi { x = hi; }
    return x;
}

fn main() -> i32 {
    const s1 = add(10, 20);
    const s2 = add(1.5, 2.5);
    if s2 > 3.0 {
        return clamp(s1, 0, 25);
    }
    return 0;
}