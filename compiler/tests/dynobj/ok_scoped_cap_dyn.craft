// Scoped capabilities with `dyn_ref` requirement forwarding.
requirement Clock(T: type) {
    fn now(self: ref(T)) -> i32;
}

struct FakeClock { t: i32 }
fn fake_now(self: ref(FakeClock)) -> i32 { return self.t; }
satisfy Clock(FakeClock) { const now = fake_now; }

fn read_clock(a: lifetime) -> i32 using (clk: dyn_ref(a, Clock)) {
    return clk.now();
}

fn handle(a: lifetime) -> i32 using (clk: dyn_ref(a, Clock)) {
    return read_clock();
}

fn main() -> i32 {
    const fc = FakeClock { t: 42 };
    provide (&fc as dyn_ref(_, Clock)) {
        const t = handle();
        if t != 42 { return 1; }
    }
    return 0;
}
