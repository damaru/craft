// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/regstack-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: long double has no SafeC spelling and maps to f64; the 0.5L
// c-note: literal becomes 0.5. File-scope var globals are read and
// c-note: written inside unsafe (E401).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var gc: f64 = 5.0;
var gu: f64 = 1.0;
var gy2: f64 = 11.0;
var gy1: f64 = 17.0;
var gx: f64 = 0.0;
var gy: f64 = 0.0;
var gz: f64 = 0.0;
var gt: f64 = 0.0;
var gr: f64 = 0.0;
var gs: f64 = 0.0;
fn main() -> i32 {
    unsafe {
        gx = (gc + gu) * gy2;
        gy = gc - gu - gu;
        gz = gc + gu + gu;
        gt = (gc - gu) * gy1;
        gx = gx - (gz + gu);
        gr = gy * gy1;
        gs = gz * gy2;
        gt = gt - gy;
        gy = (gu - gy) + gr;
        gz = gs - (gz + gu + gu);
        gr = (gy2 + gu) * gy1;
        gy1 = gy2 * gy1;
        gr = gr - gy2;
        gy1 = gy1 - 0.5;
        if (gz != 68.0 || gy != 49.0 || gx != 58.0 || gy1 != 186.5 || gr != 193.0 || gs != 77.0 || gt != 65.0 || gy2 != 11.0) {
            abort();
        }
    }
    exit(0 as c_int);
    return 0;
}
