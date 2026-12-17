// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr83477.c
// tags: portable c89 needs-libc
// c-note: the ternary in pl becomes if/else; global yf is in unsafe; !yf
// c-note: becomes an explicit bool-to-int conversion.
var yf: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn pl(q5: i32, nd: i32) -> void {
    unsafe {
        var hp: c_uint = q5 as c_uint;
        var zx: i32 = 0;
        if (q5 == 0) {
            zx = hp as i32;
        } else {
            zx = ((hp / (q5 as c_uint)) as i32);
        }
        var cond: bool = ((((nd < 2) as i32) * zx) != 0);
        if (cond) {
            yf = nd;
        } else {
            yf = 0;
        }
    }
}
fn main() -> i32 {
    unsafe {
        pl(1, ((yf == 0) as i32));
        if (yf != 1) {
            abort();
        }
    }
    return 0;
}
