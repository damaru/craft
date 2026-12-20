// Runtime test for Task handles: start-call/captured expressions, join results,
// cancellation, and move-only handle storage.
include(std/sync.sc);
use io = cinclude("stdio.h");

fn work(x: i32) -> i32 { return x + 1; }
fn slow() -> i32 {
    const _ = sleep(1000);
    return 5;
}

fn main() -> i32 {
    const r1: Result(i32, Cancelled) = scope {
        var t = start work(10);
        t.join()
    };
    match r1 {
        Ok(v) => { if v != 11 { return 1; } }
        Err(_) => { return 2; }
    }

    const x: i32 = 20;
    const r2: Result(i32, Cancelled) = scope {
        var t = start work(x);
        t.join()
    };
    match r2 {
        Ok(v) => { if v != 21 { return 3; } }
        Err(_) => { return 4; }
    }

    const r3: Result(i32, Cancelled) = scope {
        var t = start slow();
        t.cancel();
        t.join()
    };
    match r3 {
        Ok(_) => { return 5; }
        Err(_) => { }
    }

    unsafe { io.printf("task join ok\n"); }
    return 0;
}
