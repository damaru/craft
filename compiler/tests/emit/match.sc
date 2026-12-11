enum Color { Red, Green, Blue }

fn main() -> i32 {
    const c: Color = Color.Green;
    var r: i32 = 0;
    match c {
        Color.Red => { r = 1; }
        Color.Green => { r = 2; }
        Color.Blue => { r = 3; }
    }
    return r;
}
