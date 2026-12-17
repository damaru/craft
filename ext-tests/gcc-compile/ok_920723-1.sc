// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920723-1.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: STACK_SIZE is undefined, so the #if branch is not taken and
// c-note: GITT_SIZE resolves to the #ifndef fallback 150. K&R
// c-note: definition normalised; implicit-int return becomes void.
// c-note: sqrt and malloc come from cinclude (the C file relies on
// c-note: implicit declarations). Uninitialised locals are zeroed.
// c-note: Pointer indexing and the malloc pointer cast are in unsafe.
use lib = cinclude("stdlib.h");
use m = cinclude("math.h");
struct vector_t {
    x: f64,
    y: f64
}
fn f(count: i32, pos: ptr vector_t, r: f64, rho: ptr f64) -> void {
    var i: i32 = 0;
    var j: i32 = 0;
    var miny: i32 = 0;
    var maxy: i32 = 0;
    var hy: i32 = 0;
    var help: f32 = 0.0;
    var d: f32 = 0.0;
    var gitt: [150][150]i32 = [[0, ..], ..];
    var data: ptr i32 = null;
    unsafe {
        data = lib.malloc((count as usize) * sizeof(i32)) as ptr i32;
    }
    for (i = 0; i < count; i += 1) {
        unsafe {
            rho[i] = 0.0;
        }
    }
    for (i = 1; i < count; i += 1) {
        for (hy = miny; hy <= maxy; hy += 1) {
            while (j >= 0) {
                unsafe {
                    var pi: vector_t = pos[i];
                    var pj: vector_t = pos[j];
                    d = (pi.y - pj.y) as f32;
                }
                if (d <= (r as f32)) {
                    d = m.sqrt(d as f64) as f32;
                    unsafe {
                        rho[i] = rho[i] + (help as f64);
                    }
                }
            }
        }
    }
}
