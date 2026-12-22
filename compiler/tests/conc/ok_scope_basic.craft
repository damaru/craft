// q: Q112 Q125
fn work(x: i32) -> i32 { return x + 1; }

fn run() -> i32 {
    const a: i32 = scope {
        const t = start work(10);
        42
    };
    const b: i32 = scope timeout(250ms) {
        const t2 = spawn work(20);
        a
    };
    return b;
}
