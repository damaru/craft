// source: refs/zig/test/c/ctype.zig
// tags: portable zig needs-libc c99
// c-note: std.c toupper/tolower modelled via cinclude ctype.h; EOF is -1, expectEqual failures become return 1
use io = cinclude("ctype.h");

fn main() -> i32 {
    var a: c_int = 97;
    var A: c_int = 65;
    var bang: c_int = 33;
    var eof: c_int = -1;
    if (io.toupper(a) != A) {
        return 1;
    }
    if (io.toupper(A) != A) {
        return 1;
    }
    if (io.toupper(bang) != bang) {
        return 1;
    }
    if (io.toupper(eof) != eof) {
        return 1;
    }
    if (io.tolower(A) != a) {
        return 1;
    }
    if (io.tolower(a) != a) {
        return 1;
    }
    if (io.tolower(bang) != bang) {
        return 1;
    }
    if (io.tolower(eof) != eof) {
        return 1;
    }
    return 0;
}
