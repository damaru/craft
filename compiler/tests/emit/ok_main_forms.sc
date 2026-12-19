// q: Q148
// The argc/argv form of `main` (Q148, language.md §2.3) receives a count of
// the command-line arguments and a slice over a copy of them; the slice's
// length agrees with `argc`.
// run: argc=1 ok=1
// xfail: ISS-749 legacy build path: the argc/argv entry form and generic/iterator lowering are not in the HIR-slice build (M6c2/SIR build switch)
use io = cinclude("stdio.h");

fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    var ok: i32 = 0;
    if argv.len == argc as usize {
        ok = 1;
    }
    unsafe {
        io.printf("argc=%d ok=%d\n", argc, ok);
    }
    return 0;
}
