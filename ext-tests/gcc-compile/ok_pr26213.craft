// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr26213.c
// tags: portable c99 gcc-ext
// c-note: the anonymous struct gets the name ts_s. overflow is a var
// c-note: bool parameter; overflow |= 1 on a _Bool is spelled
// c-note: overflow = true (bitwise or is undefined on bool, TI-19).
// c-note: Uninitialized ts_sleep is zero-initialized. foo is an
// c-note: implicit declaration normalized to extern. for(;;) is a
// c-note: while(true) with a break.
struct ts_s {
    tv_nsec: i32
}
extern "C" {
    fn foo(ts: ts_s) -> i32;
}
fn xnanosleep(var overflow: bool) -> void {
    var ts_sleep: ts_s = ts_s { tv_nsec: 0 };
    if (0 <= ts_sleep.tv_nsec) {
        overflow = true;
    }
    while (true) {
        if (overflow) {
            ts_sleep.tv_nsec = 0;
        }
        var fv: i32 = foo(ts_sleep);
        if (fv != 0) {
            break;
        }
    }
}
