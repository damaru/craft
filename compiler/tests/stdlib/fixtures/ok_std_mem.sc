// Runtime test for std/mem (AllocErr.message).
use mem = include(std/mem.sc);

fn main() -> i32 {
    var e: mem.AllocErr = mem.AllocErr { size: 12 };
    const m: str = e.message();
    // Exercise the message (must not trap).
    if m.len == 0 { return 1; }
    return 0;
}
