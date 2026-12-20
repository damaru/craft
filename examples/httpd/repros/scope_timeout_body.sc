// Repro: `scope timeout(d)` does not apply the deadline to the scope body
// task, so a blocking `sleep` in the body runs to completion instead of
// being cancelled at d ms. Expected: prints "cancelled" after ~200ms.
// Actual: prints "slept" after ~1000ms.
use io = include(std/io.sc);
fn slow() -> i32 {
    match sleep(1000) {
        Ok(_) => { io.println("slept"); return 200; }
        Err(_) => { io.println("cancelled"); return 504; }
    }
}
fn main() -> i32 {
    const r: i32 = scope timeout(200ms) {
        slow()
    };
    const _ = r;
    return 0;
}
