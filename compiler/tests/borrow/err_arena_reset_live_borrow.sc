// flags: -I tests/lib -I compiler/tests/lib
// q: Q122 Q127 Q162
// expect: E001 line 15
// §10.10 / memory.md §1: `ar.alloc(v)` borrows the arena variable as
// `ref(a, Arena)` and `reset()` requires `^ar`, so resetting while an
// allocated borrow is still live is E001. The language's E011 ("borrow from
// an arena used after it was destroyed") is the same situation at a longer
// distance; as recorded for this compiler, the checked path is this E001 and
// E011 is not emitted.
use arena = include(std/arena.sc);

fn reset_while_borrowed() -> i32 {
    var ar: arena.Arena = arena.Arena.new(64);
    const p: mut(i32) = ar.alloc(1);
    ar.reset();
    return *p;
}
fn main() -> i32 { return 0; }
