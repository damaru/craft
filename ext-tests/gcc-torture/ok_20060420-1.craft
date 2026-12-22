// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20060420-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: the GCC vector_size(16) float typedef and its vector loads,
// c-note: adds and stores are rewritten as the equivalent scalar
// c-note: elementwise loop over 4 * z = 16 floats; __attribute__((noinline))
// c-note: is dropped; the 16-byte alignment offset for dst is computed
// c-note: from the buffer address with wrapping usize arithmetic; loop
// c-note: variables are renamed per loop (k1/kk/k2/k3, i2).
var buffer: [64]f32 = [0.0, ..];
extern "C" {
    fn abort() -> void;
}
fn foo(dst: ptr f32, src: ptr ptr f32, a: i32, n: i32) -> void {
    var j: i32 = 0;
    unsafe {
        while (j < n && (((dst as usize) + (j as usize)) & (15 as usize)) != 0 as usize) {
            var t: f32 = src[0][j];
            for (var k1: i32 = 1; k1 < a; k1 += 1) {
                t += src[k1][j];
            }
            dst[j] = t;
            j += 1;
        }
        while (j < n - 15) {
            for (var kk: i32 = 0; kk < 16; kk += 1) {
                var jj: i32 = j + kk;
                var t: f32 = src[0][jj];
                for (var k2: i32 = 1; k2 < a; k2 += 1) {
                    t += src[k2][jj];
                }
                dst[jj] = t;
            }
            j += 16;
        }
        while (j < n) {
            var t: f32 = src[0][j];
            for (var k3: i32 = 1; k3 < a; k3 += 1) {
                t += src[k3][j];
            }
            dst[j] = t;
            j += 1;
        }
    }
}
fn main() -> i32 {
    var src: [2]ptr f32 = [null, null];
    unsafe {
        var base: ptr f32 = (&buffer[0]) as ptr f32;
        var addr: usize = base as usize;
        var offbytes: usize = ((0 as usize) - addr) & (63 as usize);
        var elemoff: usize = offbytes / (4 as usize);
        var dst: ptr f32 = base + elemoff;
        src[0] = dst + (16 as usize);
        src[1] = dst + (32 as usize);
        for (var i: i32 = 0; i < 16; i += 1) {
            src[0][i] = (i as f32) + (11 as f32) * (i as f32);
            src[1][i] = (i as f32) + (12 as f32) * (i as f32);
        }
        foo(dst, (&src[0]) as ptr ptr f32, 2, 16);
        for (var i2: i32 = 0; i2 < 16; i2 += 1) {
            var e: f32 = (i2 as f32) + (11 as f32) * (i2 as f32) + (i2 as f32) + (12 as f32) * (i2 as f32);
            if (dst[i2] != e) {
                abort();
            }
        }
    }
    return 0;
}
