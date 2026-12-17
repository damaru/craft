// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr109925.c
// tags: portable c89 needs-libc
// c-note: the globals a/c/f become var globals accessed in
// c-note: unsafe (c is the outer loop counter, read each
// c-note: iteration); the char buffer pointer b becomes direct
// c-note: indexing of h, with b[e++] = d /= 10 sequenced as
// c-note: nd = d / 10, h[e] = nd, d = nd, e += 1.
var a_g: i32 = 0;
var c_g: i32 = 0;
var f_g: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var g: [2]i32 = [0, 0];
    while (true) {
        var cv: i32 = 0;
        unsafe {
            cv = c_g;
        }
        if (!(cv < 2)) {
            break;
        }
        var h: [20]c_char = [0, ..];
        var d: i32 = 48;
        var e: i32 = 0;
        while (d != 0 && e < 5) {
            var nd: i32 = d / 10;
            h[e] = nd as c_char;
            d = nd;
            e += 1;
        }
        unsafe {
            f_g = e;
        }
        var idx: i32 = e - 2 + cv;
        g[idx] = 0;
        unsafe {
            c_g = c_g + 1;
        }
    }
    while (true) {
        while (true) {
            var av: i32 = 0;
            unsafe {
                av = a_g;
            }
            if (!(av <= 4)) {
                break;
            }
            if (g[0] != 0) {
                break;
            }
            unsafe {
                a_g = a_g + 1;
            }
        }
        break;
    }
    var av2: i32 = 0;
    unsafe {
        av2 = a_g;
    }
    if (av2 != 5) {
        abort();
    }
    return 0;
}
