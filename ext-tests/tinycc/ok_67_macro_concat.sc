// source: refs/tinycc/tests/tests2/67_macro_concat.c
// tags: portable c89 needs-libc needs-cpp
// run: jim: 21, bob: 42
// run: jim: 63
// c-note: P(jim,) expands to jim ; bob, so bob=jim is followed by
// c-note: bob *= 2. Q(+,)3 expands to + +3 (paste with empty arg).
use io = cinclude("stdio.h");

fn main() -> i32 {
    var bob: i32 = 0;
    var jim: i32 = 21;
    bob = jim;
    bob = bob * 2;
    io.printf("jim: %d, bob: %d\n", jim, bob);
    jim = 60 + 3;
    io.printf("jim: %d\n", jim);
    return 0;
}
