// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20021230-1.c
// tags: portable c89
// c-note: the globals r and t are file-scope var items accessed inside
// c-note: unsafe; the mask/shift expression is sequenced.
var r: i32 = 0;
var t: i32 = 0;
fn initRGB() -> void {
    var rv: i32 = 0;
    unsafe {
        rv = r;
    }
    var a: i32 = (rv * 255) / 3;
    var b: i32 = a & 255;
    var s: i32 = b << 16;
    unsafe {
        t = s;
    }
}
