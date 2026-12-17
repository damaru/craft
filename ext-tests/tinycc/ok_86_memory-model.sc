// source: refs/tinycc/tests/tests2/86_memory-model.c
// tags: portable c89 needs-libc needs-cpp
// run: Ok
// c-note: The __LP64__ branch is selected by hand (Linux LP64); the
// c-note: __LLP64__/__ILP32__/fallback branches are dropped.
use io = cinclude("stdio.h");

fn main() -> i32 {
    var pv: ptr void = null;
    if (sizeof(c_short) == (2 as usize) && sizeof(i32) == (4 as usize) && sizeof(c_long) == (8 as usize) && sizeof(c_longlong) == (8 as usize) && sizeof(typeof(pv)) == (8 as usize)) {
        io.printf("Ok\n");
    } else {
        io.printf("KO __LP64__\n");
    }
    return 0;
}
