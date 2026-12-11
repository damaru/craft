fn add(a: i32, b: i32) -> i32 { return a + b; }

fn main() -> i32 {
    var x: i32 = 3;
    x = x * 2 + 1;
    return add(x, 4);
}
