// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20060412-1.c
// tags: portable c89 needs-libc
// c-note: all pointer arithmetic, comparisons and field work is inside
// c-note: unsafe; the pointer difference q - p is computed as a usize
// c-note: difference of the two addresses; --q > p is sequenced as
// c-note: decrement-then-compare inside the loop.
struct S {
    o: c_long,
}
struct T {
    o: c_long,
    m: [82]S,
}
var t: T = T { o: 0 as c_long, m: [S { o: 0 as c_long }, ..] };
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var p: ptr S = null;
    var q: ptr S = null;
    unsafe {
        p = (&t) as ptr S;
        var pt: ptr T = p as ptr T;
        p = (&((*pt).m[0])) as ptr S;
        q = p + (82 as usize);
        while (true) {
            q = q - (1 as usize);
            if (!(q > p)) {
                break;
            }
            (*q).o = -1 as c_long;
        }
        (*q).o = 0 as c_long;
        if (q > p) {
            abort();
        }
        if (((q as usize) - (p as usize)) != 0 as usize) {
            abort();
        }
    }
    return 0;
}
