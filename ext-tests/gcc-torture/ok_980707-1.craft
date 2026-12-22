// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/980707-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: the function-local static arglist becomes a file-scope var
// c-note: array; strcpy/strcmp come from cinclude string.h; all pointer
// c-note: dereferences, indexing of args, and global arglist accesses
// c-note: are in unsafe; *(input++) = 0 is sequenced as store then
// c-note: increment; string literals become c_char arrays; the unused
// c-note: local i in main is dropped.
use cs = cinclude("string.h");
var arglist: [256]ptr c_char = [null, ..];
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn buildargv(var input: ptr c_char) -> ptr ptr c_char {
    var numargs: i32 = 0;
    unsafe {
        while (true) {
            while (*input == (' ' as c_char)) {
                input = input + 1;
            }
            if (*input == (0 as c_char)) {
                break;
            }
            arglist[numargs] = input;
            numargs += 1;
            while (*input != (' ' as c_char) && *input != (0 as c_char)) {
                input = input + 1;
            }
            if (*input == (0 as c_char)) {
                break;
            }
            *input = 0 as c_char;
            input = input + 1;
        }
        arglist[numargs] = null;
        return (&arglist[0]) as ptr ptr c_char;
    }
}
fn main() -> i32 {
    var args: ptr ptr c_char = null;
    var input: [256]c_char = [0, ..];
    var lit: [5]c_char = [' ' as c_char, 'a' as c_char, ' ' as c_char, 'b' as c_char, 0];
    var sa: [2]c_char = ['a' as c_char, 0];
    var sb: [2]c_char = ['b' as c_char, 0];
    unsafe {
        cs.strcpy((&input[0]) as ptr c_char, (&lit[0]) as ptr const c_char);
        args = buildargv((&input[0]) as ptr c_char);
        if (cs.strcmp(args[0], (&sa[0]) as ptr const c_char) != 0) {
            abort();
        }
        if (cs.strcmp(args[1], (&sb[0]) as ptr const c_char) != 0) {
            abort();
        }
        if (args[2] != null) {
            abort();
        }
    }
    exit(0);
    return 0;
}
