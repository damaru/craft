// Runtime test for std/arena (Arena basic).
use arena = include(std/arena.sc);

fn main() -> i32 {
    var a: arena.Arena = arena.Arena.new(64);
    if a.used() != 0 { return 1; }
    if a.capacity() != 64 { return 2; }
    a.reset();
    if a.used() != 0 { return 3; }
    return 0;
}
