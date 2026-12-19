// expect: E399 line 6
// q: Q125
fn work(x: i32) -> i32 { return x; }

fn bad() -> void {
    const t = start work(1);
}
