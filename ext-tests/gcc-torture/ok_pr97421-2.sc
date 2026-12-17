// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr97421-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the pointer chain d=&c, e=&d, f=&e is built from locals in
// c-note: main inside unsafe; loop counters a/b/h are local mirrors
// c-note: of the globals (b written back, ending at 3).
var a_g: i32 = 0;
var b_g: i32 = 0;
var c_g: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var dp: ptr i32 = null;
    var ep: ptr ptr i32 = null;
    var fp: ptr ptr ptr i32 = null;
    unsafe {
        dp = (&c_g) as ptr i32;
        ep = (&dp) as ptr ptr i32;
        fp = (&ep) as ptr ptr ptr i32;
    }
    var av: i32 = 2;
    var bv: i32 = 0;
    var hv: i32 = 0;
    while (av != 0) {
        hv = 0;
        while (hv <= 2) {
            bv = 0;
            while (bv <= 2) {
                unsafe {
                    ***fp = 6;
                }
                bv += 1;
            }
            hv += 1;
        }
        av -= 1;
    }
    unsafe {
        a_g = av;
        b_g = bv;
    }
    var bv2: i32 = 0;
    unsafe {
        bv2 = b_g;
    }
    if (bv2 != 3) {
        abort();
    }
    return 0;
}
