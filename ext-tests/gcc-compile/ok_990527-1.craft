// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/990527-1.c
// tags: portable c89
// c-note: locals are zero-initialized; the static globals are read
// c-note: through temps inside unsafe; c_short fields get explicit casts.
struct XWindowAttributes { dummy: i32, width: i32, height: i32 }
struct XPoint { x: c_short, y: c_short }
extern "C" {
    fn ya_random() -> c_uint;
    fn XDrawPoints(points: ptr XPoint, n: i32) -> i32;
}
var iterations: i32 = 0;
var offset: i32 = 0;
var xsym: i32 = 0;
var ysym: i32 = 0;
fn hurm() -> void {
    var xgwa: XWindowAttributes = XWindowAttributes { dummy: 0, width: 0, height: 0 };
    var xlim: i32 = 0;
    var ylim: i32 = 0;
    var x: i32 = 0;
    var y: i32 = 0;
    var points: [4]XPoint = [XPoint { x: 0, y: 0 }, ..];
    var i: i32 = 0;
    while (true) {
        var iters: i32 = 0;
        unsafe {
            iters = iterations;
        }
        if (!(i < iters)) {
            break;
        }
        var j: i32 = 0;
        j += 1;
        var xs: i32 = 0;
        unsafe {
            xs = xsym;
        }
        if (xs != 0) {
            points[j as usize].x = (xlim - x) as c_short;
            j += 1;
        }
        points[j as usize].x = x as c_short;
        j += 1;
        i += 1;
    }
}
