// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/990801-1.c
// tags: portable c89
// c-note: the K&R extern declarations get typed signatures; token is
// c-note: renamed token_fn (prelude name collision). switch becomes
// c-note: match with a default arm.
extern "C" {
    fn getch() -> i32;
    fn class(ch: i32) -> i32;
}
fn token_fn() -> i32 {
    var state: i32 = 1;
    while (true) {
        var c: i32 = 0;
        c = getch();
        match (state) {
            1 => { }
            4 => { }
            5 => { }
            6 => {
                var cc: i32 = class(c);
                match (cc) {
                    default => { }
                }
            }
            7 => { }
            default => { }
        }
    }
}
