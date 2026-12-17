// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr70602.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the packed struct with 1- and 20-bit bit-fields is
// c-note: rewritten with plain i32 fields (values 0/9 fit the
// c-note: declared widths, packed layout is not observed); the
// c-note: array is filled uniformly and the four zero entries
// c-note: are restored at indices 3, 7, 11, 15 and 19.
extern "C" {
    fn abort() -> void;
}
struct S { s: i32, t: i32 }
var a: i32 = 0;
var b: i32 = 0;
var c: i32 = 0;
fn main() -> i32 {
    unsafe {
        while (a < 1) {
            var e: [21]S = [S { s: 0, t: 9 }, ..];
            e[3] = S { s: 0, t: 0 };
            e[7] = S { s: 0, t: 0 };
            e[11] = S { s: 0, t: 0 };
            e[15] = S { s: 0, t: 0 };
            e[19] = S { s: 0, t: 0 };
            b = if (b != 0 || e[0].s != 0) { 1 } else { 0 };
            c = e[0].t;
            a += 1;
        }
        return 0;
    }
}
