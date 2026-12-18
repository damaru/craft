// flags: -I tests/lib -I compiler/tests/lib
// q: Q122 Q127
// §10.10 / memory.md §1: once the arena-allocated borrow's last use has
// passed, the shared loan of the arena is dead (NLL), so `ar.reset()` is
// accepted and the borrow is not used after the reset (no E011).
use arena = include(std/arena.sc);

fn reset_after_last_use() -> i32 {
    var ar: arena.Arena = arena.Arena.new(64);
    const p: mut(i32) = ar.alloc(1);
    const x: i32 = *p;
    ar.reset();
    return x;
}
fn main() -> i32 { return 0; }
