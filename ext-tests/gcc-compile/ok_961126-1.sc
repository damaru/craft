// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/961126-1.c
// tags: portable c89
// c-note: the 32 repeated goto quit checks become a counted loop with
// c-note: a quit flag; the final i = -i before the quit label runs
// c-note: only when no check jumps. sub/sub2 prototypes become extern
// c-note: declarations. *p reads are inside unsafe. main falls off the
// c-note: end in C so a return 0 is added.
extern "C" {
    fn sub() -> i32;
    fn sub2(v: i32) -> i32;
}
var p: ptr i32 = null;
fn main() -> i32 {
    var i: i32 = sub();
    var quit: bool = false;
    for (var n: i32 = 0; n < 32; n += 1) {
        i = -i;
        var pv: i32 = 0;
        unsafe {
            pv = *p;
        }
        if (pv != i) {
            quit = true;
            break;
        }
    }
    if (!quit) {
        i = -i;
    }
    var r: i32 = sub2(i);
    return 0;
}
