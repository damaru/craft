// source: refs/tinycc/tests/tests2/123_vla_bug.c
// tags: portable c89 needs-libc needs-cpp
// run: default: i = 0
// run: reached 3
// run: after do_cmddefault: i = 2
// run: default: i = 3
// run: default: i = 4
// c-note: The #if 0 branch is dropped. The VLA buf and goto do_cmd
// c-note: in case 10 are dead code (i < 5) and are dropped, taking
// c-note: the strlen use with them; case 1 fall-through to do_cmd
// c-note: becomes sequential statements in the match arm. Global
// c-note: str is renamed str_g and switch becomes match.
use io = cinclude("stdio.h");
var str_g: [7]c_char = ['b' as c_char, 'l' as c_char, 'a' as c_char, 'b' as c_char, 'l' as c_char, 'a' as c_char, 0 as c_char];
var g: i32 = 0;
fn main() -> i32 {
    var i: i32 = 0;
    for (i = 0; i < 5; i += 1) {
        match (i) {
            10 => { }
            1 => {
                io.printf("reached 3\n");
                io.printf("after do_cmd");
            }
            default => {
                unsafe {
                    g = g + 1;
                }
                io.printf("default: i = %d\n", i);
            }
        }
    }
    return 0;
}
