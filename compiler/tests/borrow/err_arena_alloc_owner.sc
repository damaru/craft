// flags: -I tests/lib -I compiler/tests/lib
// expect: E320 line 8 col 37
// q: Q127
// memory.md §1: an arena allocation of a type that needs a drop is E320.
use arena = include(std/arena.sc);

fn bad(a: ref(arena.Arena)) -> void {
    const p: mut(own(i32)) = a.alloc(box(1));
}

fn main() -> i32 {
    return 0;
}
