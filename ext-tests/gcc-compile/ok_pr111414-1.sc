// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr111414-1.c
// tags: portable c89 gcc-ext
// c-note: GNU omitted-operand ?: (b >= 2) ?: (i >> b) expands to
// c-note: (b >= 2) ? (b >= 2) : (i >> b); sequenced here. h(0 != j)
// c-note: is h(1) since j is a defined function. Var globals inside unsafe.
var a: i32 = 0;
var b: i32 = 0;
var c: i32 = 0;
var d: i32 = 0;
var e: i32 = 0;
var f: i32 = 0;
var g: i32 = 0;
fn h(i: i32) -> i32 {
    var bv: i32 = 0;
    var cond: bool = false;
    unsafe {
        bv = b;
        cond = bv >= 2;
    }
    var r: i32 = 0;
    if (cond) {
        r = bv;
    } else {
        r = i >> bv;
    }
    return r;
}
fn j() -> void {
    var k: i32 = 0;
    var l: ptr i32 = null;
    unsafe {
        l = (&c) as ptr i32;
    }
    while (true) {
        var dv: i32 = 0;
        unsafe {
            dv = d;
        }
        if (dv == 0) {
            break;
        }
        var gv: i32 = h(1);
        unsafe {
            g = gv;
        }
        var ft: i32 = 0;
        unsafe {
            var av: i32 = a;
            f = gv >> av;
            ft = f;
        }
        k = ft << 7;
        if (k > 5) {
            unsafe {
                e = k;
            }
        } else {
            unsafe {
                e = 0;
            }
        }
        unsafe {
            var ev: i32 = e;
            *l = (*l) ^ ev;
            d += 1;
        }
    }
}
