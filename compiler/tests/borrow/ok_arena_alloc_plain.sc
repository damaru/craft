// flags: -I tests/lib -I compiler/tests/lib
// q: Q127
// memory.md §1: an arena allocation of a plain drop-free type is accepted.
use arena = include(std/arena.sc);

fn ok(a: ref(arena.Arena)) -> void {
    const p: mut(i32) = a.alloc(1);
}

fn main() -> i32 {
    return 0;
}
