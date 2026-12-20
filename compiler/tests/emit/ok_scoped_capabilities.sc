// mode: run
// run: 15 105 15 42
// Scoped capabilities: `using (...)`, `provide (...) { ... }`, transitive forwarding, and shadowing.
use io = cinclude("stdio.h");

fn add_bias(x: i32) -> i32 using (bias: i32) {
    return x + bias;
}

fn forward_bias(x: i32) -> i32 using (bias: i32) {
    return add_bias(x);
}

struct FakeClock { t: i32 }

fn read_clock(a: lifetime) -> i32 using (clk: ref(a, FakeClock)) {
    return clk.t;
}

fn main() -> i32 {
    var a: i32 = 0;
    var b: i32 = 0;
    var c: i32 = 0;
    var d: i32 = 0;
    const fc = FakeClock { t: 42 };

    provide (10 as i32) {
        a = forward_bias(5);
        provide (100 as i32) {
            b = add_bias(5);
        }
        c = add_bias(5);
    }

    provide (&fc) {
        d = read_clock();
    }

    unsafe { io.printf("%d %d %d %d\n", a, b, c, d); }
    return 0;
}
