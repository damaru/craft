// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20120919-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: noinline/noclone and the int32plus dg directive dropped. File-scope
// c-note: pointers pd/pi renamed gpd/gpi and set in main inside unsafe (item-
// c-note: level borrow of a global is E401). init's dummy[0] store and the loop's
// c-note: pd/pi accesses are in unsafe via local copies.
var vd: [2]f64 = [1.0, 0.0];
var vi: [2]i32 = [1234567890, 0];
var gpd: ptr f64 = null;
var gpi: ptr i32 = null;
extern "C" {
    fn abort() -> void;
}
fn init(n: ptr i32, dummy: ptr i32) -> void {
    var np: ptr i32 = n;
    var dp: ptr i32 = dummy;
    unsafe {
        if (np == null) {
            dp[0] = 0;
        }
    }
    return;
}
fn main() -> i32 {
    var dummy: [1532]i32 = [0, ..];
    var i: i32 = 0 - 1;
    var n: i32 = 1;
    var s: i32 = 0;
    unsafe {
        gpd = (&vd[0]) as ptr f64;
        gpi = (&vi[0]) as ptr i32;
    }
    init((&n) as ptr i32, (&dummy[0]) as ptr i32);
    while (i < n) {
        if (i == 0) {
            unsafe {
                var pdp: ptr f64 = gpd;
                var pip: ptr i32 = gpi;
                var idx: usize = i as usize;
                if (pdp[idx] > 0.0) {
                    if (pip[idx] > 0) {
                        s += pip[idx];
                    }
                }
                pdp[idx] = (pip[idx]) as f64;
            }
        }
        i += 1;
    }
    if (s != 1234567890) {
        abort();
    }
    return 0;
}
