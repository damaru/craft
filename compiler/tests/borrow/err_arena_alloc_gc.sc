// flags: -I tests/lib -I compiler/tests/lib
// expect: E013 line 9 col 36
// q: Q55 Q127
// memory.md §1: an arena buffer is not traced, so a GC-carrying element type
// is E013.
use arena = include(std/arena.sc);

fn bad(a: ref(arena.Arena), g: gc(i32)) -> void {
    const p: mut(gc(i32)) = a.alloc(g);
}

fn main() -> i32 {
    return 0;
}
