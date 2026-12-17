// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr94238.c
// tags: portable c89 gcc-ext
// c-note: the enumerators false/true are SafeC bool literals,
// c-note: so they are renamed false_e/true_e. The uninitialised
// c-note: _Bool g and int j become zero-valued locals. Logical
// c-note: expressions on ints are sequenced with != 0 tests
// c-note: and the bool results cast back to i32; the discarded
// c-note: h && j && fn3() clause is sequenced. Global accesses
// c-note: are inside unsafe; the unspecified-parameter
// c-note: prototypes become extern () declarations.
enum a_e {
    false_e = 0,
    true_e = 1
}
var a: a_e = a_e.false_e;
var b: i32 = 0;
var c: i32 = 0;
var d: i32 = 0;
var e: i32 = 0;
var f: i32 = 0;
extern "C" {
    fn fn3() -> i32;
    fn fn2() -> void;
}
fn fn1() -> void {
    var g: bool = false;
    var h: bool = false;
    var i: bool = false;
    var j: i32 = 0;
    unsafe {
        var cv: bool = ((b != 0) && (f != 0)) || (d != 0);
        c = cv as i32;
    }
    var bv: i32 = 0;
    var dv: i32 = 0;
    var ev: i32 = 0;
    var mv: i32 = 0;
    var cv2: i32 = 0;
    unsafe {
        bv = b;
        dv = d;
        ev = e;
        mv = a as i32;
        cv2 = c;
    }
    if (cv2 != 0) {
        if (dv != 0) {
            i = true;
        }
        var k: bool = bv != 0;
        var l: i32 = ev;
        var m: i32 = mv;
        g = (k && (l < m)) || (l > m);
    }
    if (g) {
        h = true;
    }
    if (i) {
        fn2();
    }
    if (h) {
        if (j != 0) {
            fn3();
        }
    }
}
