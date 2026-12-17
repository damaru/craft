// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr110166-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the two signed 1-bit fields are used only as integer packing and
// c-note: the test values -1/0 fit a signed 1-bit field exactly, so they
// c-note: become plain i32 fields; the inner struct variable t is tt;
// c-note: noinline dropped.
extern "C" {
    fn abort() -> void;
}
struct sb { t: i32, t1: i32 }
fn f(var t: sb) -> i32 {
    var cv: i32 = t.t;
    var dv: i32 = t.t1;
    if (cv > dv) {
        t.t = dv;
    } else {
        t.t = cv;
    }
    return t.t;
}
fn main() -> i32 {
    for (var i: i32 = 0 - 1; i <= 0; i += 1) {
        for (var j: i32 = 0 - 1; j <= 0; j += 1) {
            var tt: sb = sb { t: i, t1: j };
            var r: i32 = f(tt);
            var exp: i32 = if (i < j) { i } else { j };
            if (exp != r) {
                abort();
            }
        }
    }
    return 0;
}
