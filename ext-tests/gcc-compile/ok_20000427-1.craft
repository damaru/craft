// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20000427-1.c
// tags: portable c89
// c-note: the prototype of FindNearestPowerOf2 becomes an extern block;
// c-note: global reads/writes are sequenced through temps inside unsafe.
var lwidth: i32 = 0;
var lheight: i32 = 0;
extern "C" {
    fn FindNearestPowerOf2(v: i32) -> i32;
}
fn ConvertFor3dDriver(requirePO2: i32, maxAspect: i32) -> void {
    var oldw: i32 = 0;
    var oldh: i32 = 0;
    var h: i32 = 0;
    unsafe {
        oldw = lwidth;
        oldh = lheight;
        h = lheight;
    }
    h = FindNearestPowerOf2(h);
    unsafe {
        lheight = h;
    }
    var cont: bool = true;
    while (cont) {
        var w: i32 = 0;
        var hh: i32 = 0;
        unsafe {
            w = lwidth;
            hh = lheight;
        }
        if (w / hh > maxAspect) {
            unsafe {
                lheight = lheight + lheight;
            }
        } else {
            cont = false;
        }
    }
}
